/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "sdl3_ssdx.h"

#include <SDL3/SDL.h>
#include <s3/internal/audio.h>
#include <s3/internal/sample.h>

#include "platform.h"
#include "52-errors.h"

typedef struct tSDL3_sample {
    SDL_AudioSpec format;
    Uint8 *data;
    Uint32 length;
    SDL_AudioStream *stream;
    bool loop;
} tSDL3_sample;

tPD_S3_config gPD_S3_config;
static SDL_AudioDeviceID gAudioDevice;

static tSDL3_sample *ChannelSample(tS3_channel *pChannel) {
    if (pChannel == NULL || pChannel->type != 0 || pChannel->descriptor == NULL || pChannel->descriptor->type != 0) {
        return NULL;
    }
    return pChannel->descriptor->pd_handle;
}

int C2_HOOK_FASTCALL PDS3Init(void) {
    SDL_strlcpy(gS3_path_separator, "/", sizeof(gS3_path_separator));
    SDL_strlcpy(gS3_sound_folder_name, "SOUND", sizeof(gS3_sound_folder_name));
    if (gAudioDevice == 0) {
        gAudioDevice = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    }
    return gAudioDevice != 0;
}

void C2_HOOK_FASTCALL PDS3Stop(void) {
    if (gAudioDevice != 0) {
        SDL_CloseAudioDevice(gAudioDevice);
        gAudioDevice = 0;
    }
}

int SSDXStart(void *p_hWnd, int p_DirectDraw, int p_EnumerateDDX, int p_flags) {
    /* S3 owns the audio device. */
    return 0;
}

void SSDXStop(void) {
    PDS3Stop();
}

void SSDXRelease(void) {
}

const char *C2_HOOK_FASTCALL PDS3GetWorkingDirectory(int pArg1) {
    return ".";
}

static void SDLCALL RefillSample(void *pUserdata, SDL_AudioStream *pStream, int pAdditional, int pTotal) {
    tSDL3_sample *sample = pUserdata;

    while (sample->loop && pAdditional > 0) {
        if (!SDL_PutAudioStreamData(pStream, sample->data, sample->length)) {
            break;
        }
        pAdditional -= (int)sample->length;
    }
}

void C2_HOOK_FASTCALL PDS3ReleaseSound(tS3_descriptor *pSound_descriptor) {
    tSDL3_sample *sample = pSound_descriptor->pd_handle;

    if (sample != NULL) {
        if (sample->stream != NULL) {
            SDL_DestroyAudioStream(sample->stream);
        }
        SDL_free(sample->data);
        SDL_free(sample);
        pSound_descriptor->pd_handle = NULL;
    }
}

void *C2_HOOK_FASTCALL S3BufferWav(const char *pPath, tS3_buffer_desc *pBuffer_desc) {
    char path[768];
    char filename[256];
    char resolved[PD_PATH_CAPACITY];
    tSDL3_sample *sample;

    if (gS3_low_memory_mode) {
        PDExtractFilename(filename, pPath);
        SDL_snprintf(path, sizeof(path), "DATA/%s/%s", gS3_sound_folder_name, filename);
        pPath = path;
    } else if (gS3_sound_dirname[0] != 0) {
        PDExtractFilename(filename, pPath);
        SDL_snprintf(path, sizeof(path), "%s/%s", gS3_sound_dirname, filename);
        pPath = path;
    }

    sample = SDL_calloc(1, sizeof(*sample));
    if (sample == NULL) {
        gS3_last_error = eS3_error_memory;
        return NULL;
    }
    pPath = PDResolvePath(pPath, resolved, sizeof(resolved));
    if (!SDL_LoadWAV(pPath, &sample->format, &sample->data, &sample->length)
        || sample->length == 0 || sample->length > SDL_MAX_SINT32) {
        gS3_last_error = eS3_error_readfile;
        SDL_free(sample->data);
        SDL_free(sample);
        return NULL;
    }
    sample->stream = SDL_CreateAudioStream(&sample->format, NULL);
    if (sample->stream == NULL || !SDL_SetAudioStreamGetCallback(sample->stream, RefillSample, sample)
        || !SDL_BindAudioStream(gAudioDevice, sample->stream)) {
        gS3_last_error = eS3_error_digi_init;
        if (sample->stream != NULL) {
            SDL_DestroyAudioStream(sample->stream);
        }
        SDL_free(sample->data);
        SDL_free(sample);
        return NULL;
    }
    pBuffer_desc->sample_size = sample->length;
    pBuffer_desc->sample_rate = sample->format.freq;
    pBuffer_desc->count_channels = sample->format.channels;
    pBuffer_desc->bytes_per_second = sample->format.freq * SDL_AUDIO_FRAMESIZE(sample->format);
    return sample;
}

int C2_HOOK_FASTCALL PDS3StopSampleChannel(tS3_channel *pChannel) {
    tSDL3_sample *sample = ChannelSample(pChannel);

    if (sample != NULL) {
        SDL_LockAudioStream(sample->stream);
        sample->loop = false;
        SDL_ClearAudioStream(sample->stream);
        SDL_UnlockAudioStream(sample->stream);
        if (pChannel->active && gS3_callbacks.on_sample_channel_stop != NULL) {
            gS3_callbacks.on_sample_channel_stop(pChannel);
        }
    }
    if (pChannel->active) {
        pChannel->needs_service = 1;
    }
    return 1;
}

int C2_HOOK_FASTCALL PDS3UpdateChannelVolume(tS3_channel *pChannel) {
    tSDL3_sample *sample = ChannelSample(pChannel);

    if (sample != NULL) {
        float volume = pChannel->volume_multiplier * (pChannel->owner_outlet->volume / 255.0f);
        float gain = SDL_powf(10.0f, (SDL_clamp(volume, 0.0f, 255.0f) / 255.0f - 1.0f) * 1.5f);

        SDL_SetAudioStreamGain(sample->stream, gain);
        if (gS3_callbacks.on_sample_channel_set_volume != NULL) {
            gS3_callbacks.on_sample_channel_set_volume(pChannel, pChannel->volume_multiplier);
        }
    }
    return 1;
}

int C2_HOOK_FASTCALL PDS3UpdateChannelFrequency(tS3_channel *pChannel) {
    tSDL3_sample *sample = ChannelSample(pChannel);

    if (sample != NULL && pChannel->rate > 0) {
        float ratio = SDL_min(pChannel->rate, 100000) / (float)sample->format.freq;

        SDL_SetAudioStreamFrequencyRatio(sample->stream, SDL_clamp(ratio, 0.01f, 100.0f));
    }
    return 1;
}

int C2_HOOK_FASTCALL S3PlaySample(tS3_channel *pChannel, tS3_descriptor *pDesc) {
    tSDL3_sample *sample = ChannelSample(pChannel);
    static bool logged;
    bool queued;

    if (!logged) {
        logged = true;
        dr_dprintf("SDL3: first S3 sample play (sample %s)", sample != NULL ? "loaded" : "unavailable");
    }
    if (sample == NULL || sample->stream == NULL || !SDL_LockAudioStream(sample->stream)) {
        return 0;
    }
    PDS3UpdateChannelVolume(pChannel);
    PDS3UpdateChannelFrequency(pChannel);
    SDL_ClearAudioStream(sample->stream);
    queued = SDL_PutAudioStreamData(sample->stream, sample->data, sample->length);
    sample->loop = queued && pChannel->repetitions == 0;
    if (queued && !sample->loop) {
        SDL_FlushAudioStream(sample->stream);
    }
    SDL_UnlockAudioStream(sample->stream);
    return queued;
}

int C2_HOOK_FASTCALL PDReverseAudio(tS3_channel *pChannel) {
    tSDL3_sample *sample = ChannelSample(pChannel);
    int frame_size;
    int frames;
    int i;
    int j;

    if (sample == NULL) {
        return 1;
    }
    if (sample->length > 2000000) {
        return 0;
    }
    frame_size = SDL_AUDIO_FRAMESIZE(sample->format);
    frames = sample->length / frame_size;
    SDL_LockAudioStream(sample->stream);
    for (i = 0; i < frames / 2; i++) {
        Uint8 *first = sample->data + i * frame_size;
        Uint8 *last = sample->data + (frames - i - 1) * frame_size;

        for (j = 0; j < frame_size; j++) {
            Uint8 byte = first[j];
            first[j] = last[j];
            last[j] = byte;
        }
    }
    SDL_UnlockAudioStream(sample->stream);
    return 0;
}

int C2_HOOK_FASTCALL S3ServiceChannel(tS3_channel *pChannel) {
    tSDL3_sample *sample = ChannelSample(pChannel);

    if (sample != NULL) {
        if (sample->loop || SDL_GetAudioStreamAvailable(sample->stream) > 0) {
            return 1;
        }
        PDS3StopSampleChannel(pChannel);
    }
    return 0;
}

int C2_HOOK_FASTCALL PDS3IsCDAPlaying(void) {
    return 0;
}

/* SDL core supports WAV playback. MIDI and CD audio require a decoder or device backend. */
tS3_error_codes C2_HOOK_FASTCALL PDS3StartMidiChannel(tS3_channel *pChannel) {
    return eS3_error_start_song;
}

int C2_HOOK_FASTCALL PDS3StopMidiChannel(tS3_channel *pChannel) {
    return 0;
}

int C2_HOOK_FASTCALL PDS3IsMIDIStopped(tS3_channel *pChannel) {
    return 1;
}

int C2_HOOK_FASTCALL PDS3StopCDAChannel(tS3_channel *pChannel) {
    return 0;
}

tS3_error_codes C2_HOOK_FASTCALL PDS3PlayCDAChannel(tS3_channel *pChannel) {
    return eS3_error_start_cda;
}

void C2_HOOK_FASTCALL PDS3UpdateCDAVolume(tS3_channel *pChannel, int pVolume) {
}

void C2_HOOK_FASTCALL PDS3ServiceCDA(tS32 pDelta_time) {
    tS3_outlet *outlet;
    tS3_channel *channel;

    for (outlet = gS3_state.outlets; outlet != NULL; outlet = outlet->next) {
        for (channel = outlet->channel_list; channel != NULL; channel = channel->next) {
            if (channel->active && !channel->needs_service) {
                S3ServiceChannel(channel);
            }
        }
    }
}
