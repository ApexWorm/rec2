/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

/* CD audio for SDL3: the GOG/Steam releases ship the CD tracks as music/TrackNN.ogg.
 * The compressed file is read once and decoded in small blocks from the audio stream callback. */

#include "sdl3_ssdx.h"

#include <SDL3/SDL.h>
#include <s3/internal/audio.h>

#include "platform.h"
#include "52-errors.h"

#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

#define SDL3_MUSIC_FEED_FRAMES 1024
#define SDL3_MUSIC_MAX_TRACK 99

typedef struct tSDL3_music {
    SDL_AudioStream *stream;
    stb_vorbis *decoder;
    Uint8 *file_data;
    int track;
    bool decoding;
    bool loop;
    bool paused;
    float gain;
} tSDL3_music;

static tSDL3_music gMusic = { NULL, NULL, NULL, 0, false, false, false, 1.0f };

static void MusicPath(char *pBuffer, size_t pSize, int pTrack) {
    SDL_snprintf(pBuffer, pSize, "music/Track%02d.ogg", pTrack);
}

int SDL3MusicInit(void) {
    SDL_PathInfo info;
    char path[64];
    int first = 0;
    int count = 0;
    int track;

    for (track = 1; track <= SDL3_MUSIC_MAX_TRACK; track++) {
        MusicPath(path, sizeof(path), track);
        if (SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE) {
            if (count == 0) {
                first = track;
            }
            count++;
        }
    }
    if (count == 0) {
        dr_dprintf("SDL3 music: no music/TrackNN.ogg files, CD music disabled");
    } else {
        dr_dprintf("SDL3 music: %d Ogg tracks found (first music/Track%02d.ogg)", count, first);
    }
    return count != 0;
}

/* Called with the stream locked. */
static void FeedMusic(SDL_AudioStream *pStream, int pFrames) {
    float buffer[SDL3_MUSIC_FEED_FRAMES * 2];
    bool rewound = false;
    int count;

    while (gMusic.decoding && pFrames > 0) {
        count = stb_vorbis_get_samples_float_interleaved(gMusic.decoder, 2, buffer,
            SDL_min(pFrames, SDL3_MUSIC_FEED_FRAMES) * 2);
        if (count == 0) {
            if (gMusic.loop && !rewound && stb_vorbis_seek_start(gMusic.decoder)) {
                rewound = true;
                continue;
            }
            gMusic.decoding = false;
            SDL_FlushAudioStream(pStream);
            break;
        }
        rewound = false;
        if (!SDL_PutAudioStreamData(pStream, buffer, count * 2 * (int)sizeof(float))) {
            gMusic.decoding = false;
            break;
        }
        pFrames -= count;
    }
}

static void SDLCALL MusicStreamCallback(void *pUserdata, SDL_AudioStream *pStream, int pAdditional, int pTotal) {
    FeedMusic(pStream, pAdditional / (2 * (int)sizeof(float)));
}

static void StopMusic(void) {
    if (gMusic.stream != NULL) {
        SDL_DestroyAudioStream(gMusic.stream);
    }
    if (gMusic.decoder != NULL) {
        stb_vorbis_close(gMusic.decoder);
    }
    SDL_free(gMusic.file_data);
    gMusic.stream = NULL;
    gMusic.decoder = NULL;
    gMusic.file_data = NULL;
    gMusic.track = 0;
    gMusic.decoding = false;
    gMusic.paused = false;
}

static bool StartMusic(int pTrack, bool pLoop) {
    SDL_AudioSpec format;
    SDL_IOStream *file;
    stb_vorbis_info info;
    char path[64];
    size_t size;
    int error;

    MusicPath(path, sizeof(path), pTrack);
    file = SDL_IOFromFile(path, "rb");
    if (file == NULL) {
        dr_dprintf("SDL3 music: track %d: cannot open %s", pTrack, path);
        return false;
    }
    gMusic.file_data = SDL_LoadFile_IO(file, &size, true);
    if (gMusic.file_data == NULL || size > SDL_MAX_SINT32) {
        dr_dprintf("SDL3 music: track %d: cannot read %s: %s", pTrack, path, SDL_GetError());
        StopMusic();
        return false;
    }
    gMusic.decoder = stb_vorbis_open_memory(gMusic.file_data, (int)size, &error, NULL);
    if (gMusic.decoder == NULL) {
        dr_dprintf("SDL3 music: track %d: %s is not Ogg Vorbis (stb_vorbis error %d)", pTrack, path, error);
        StopMusic();
        return false;
    }
    info = stb_vorbis_get_info(gMusic.decoder);
    format.format = SDL_AUDIO_F32;
    format.channels = 2;
    format.freq = (int)info.sample_rate;
    gMusic.track = pTrack;
    gMusic.loop = pLoop;
    gMusic.decoding = true;
    gMusic.stream = SDL_CreateAudioStream(&format, NULL);
    if (gMusic.stream == NULL || !SDL_SetAudioStreamGain(gMusic.stream, gMusic.gain)
            || !SDL_SetAudioStreamGetCallback(gMusic.stream, MusicStreamCallback, NULL)
            || !SDL_BindAudioStream(SDL3AudioDevice(), gMusic.stream)) {
        dr_dprintf("SDL3 music: track %d: cannot create a stream: %s", pTrack, SDL_GetError());
        StopMusic();
        return false;
    }
    dr_dprintf("SDL3 music: playing %s (%d Hz, %d channels%s)", path, format.freq, info.channels, pLoop ? ", looping" : "");
    return true;
}

void SDL3MusicShutdown(void) {
    StopMusic();
}

static bool MusicBusy(void) {
    bool busy;

    if (gMusic.stream == NULL || !SDL_LockAudioStream(gMusic.stream)) {
        return false;
    }
    busy = gMusic.decoding || gMusic.paused || SDL_GetAudioStreamQueued(gMusic.stream) > 0
        || SDL_GetAudioStreamAvailable(gMusic.stream) > 0;
    SDL_UnlockAudioStream(gMusic.stream);
    return busy;
}

/* The CD descriptors' file name is the track number. The WIN32 MCI version plays that
 * one track (stopping at the next) and the game picks a new one when it has ended. */
tS3_error_codes C2_HOOK_FASTCALL PDS3PlayCDAChannel(tS3_channel *pChannel) {
    long track;
    char *end;

    StopMusic();
    track = SDL_strtol(pChannel->descriptor->path, &end, 10);
    if (end == pChannel->descriptor->path || track <= 0 || track > SDL3_MUSIC_MAX_TRACK) {
        dr_dprintf("SDL3 music: bad CD track '%s'", pChannel->descriptor->path);
        return eS3_error_start_cda;
    }
    gMusic.gain = SDL_clamp(pChannel->owner_outlet->volume, 0, 255) / 255.0f;
    if (!StartMusic((int)track, pChannel->repetitions == 0)) {
        return eS3_error_start_cda;
    }
    return eS3_error_none;
}

int C2_HOOK_FASTCALL PDS3StopCDAChannel(tS3_channel *pChannel) {
    StopMusic();
    return 0;
}

int C2_HOOK_FASTCALL PDS3PauseCDA(tS3_channel *pChannel) {
    if (gMusic.stream != NULL && !gMusic.paused) {
        SDL_UnbindAudioStream(gMusic.stream);
        gMusic.paused = true;
    }
    return 0;
}

int C2_HOOK_FASTCALL PDS3ResumeCDA(tS3_channel *pChannel) {
    if (gMusic.stream != NULL && gMusic.paused) {
        gMusic.paused = false;
        SDL_BindAudioStream(SDL3AudioDevice(), gMusic.stream);
    }
    return 0;
}

int C2_HOOK_FASTCALL PDS3IsCDAPlaying(void) {
    return gS3_CDA_enabled && MusicBusy();
}

/* WIN32 leaves the CD volume alone; SDL3 applies the music outlet volume linearly. */
void C2_HOOK_FASTCALL PDS3UpdateCDAVolume(tS3_channel *pChannel, int pVolume) {
    gMusic.gain = SDL_clamp(pVolume, 0, 255) / 255.0f;
    if (gMusic.stream != NULL) {
        SDL_SetAudioStreamGain(gMusic.stream, gMusic.gain);
    }
}
