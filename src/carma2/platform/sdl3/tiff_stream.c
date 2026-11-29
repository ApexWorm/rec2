/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2026 rec2 developers
 */

#include "files.h"

#include <tiffio.h>

static tmsize_t TiffRead(thandle_t stream, void *data, tmsize_t size) {
    size_t count = SDL_ReadIO(stream, data, size);

    return SDL_GetIOStatus(stream) == SDL_IO_STATUS_ERROR ? -1 : (tmsize_t)count;
}

static tmsize_t TiffWrite(thandle_t stream, void *data, tmsize_t size) {
    return -1;
}

static toff_t TiffSeek(thandle_t stream, toff_t offset, int whence) {
    SDL_IOWhence origin = SDL_IO_SEEK_SET;

    if (whence == SEEK_CUR) {
        origin = SDL_IO_SEEK_CUR;
    } else if (whence == SEEK_END) {
        origin = SDL_IO_SEEK_END;
    }
    return SDL_SeekIO(stream, (Sint64)offset, origin);
}

static int TiffClose(thandle_t stream) {
    return SDL_CloseIO(stream) ? 0 : -1;
}

static toff_t TiffSize(thandle_t stream) {
    return SDL_GetIOSize(stream);
}

struct tiff *PDOpenTiff(const char *path, const char *mode) {
    SDL_IOStream *stream = SDL3OpenReadStream(path);
    TIFF *tif;

    if (stream == NULL) {
        return NULL;
    }
    tif = TIFFClientOpen(path, mode, stream, TiffRead, TiffWrite, TiffSeek,
        TiffClose, TiffSize, NULL, NULL);
    if (tif == NULL) {
        SDL_CloseIO(stream);
    }
    return tif;
}
