/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2026 rec2 developers
 */

#ifndef REC2_SDL3_FILES_H
#define REC2_SDL3_FILES_H

#include <SDL3/SDL.h>

#include "platform_file.h"

const char *SDL3ResolveHostPath(const char *path, char *resolved, size_t capacity);
bool SDL3FileInit(const char *argv0, const char *working_dir, const char *write_dir);
bool SDL3FileMount(const char *path);
bool SDL3FileMountWrites(void);
void SDL3FileQuit(void);
const char *SDL3WritePath(const char *path, char *buffer, size_t capacity, bool create_parents);
bool SDL3FileInfo(const char *path, SDL_PathInfo *info);
char **SDL3ListDirectory(const char *path, const char *pattern, int *count);
SDL_IOStream *SDL3OpenReadStream(const char *path);
bool SDL3LoadWAV(const char *path, SDL_AudioSpec *spec, Uint8 **data, Uint32 *length);

#endif
