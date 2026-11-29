/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#ifndef REC2_PLATFORM_FILE_H
#define REC2_PLATFORM_FILE_H

#include <stdio.h>

#define PD_PATH_CAPACITY 4096

extern void PDNormalizePathSeparators(char *path);
extern const char *PDResolvePath(const char *path, char *resolved, size_t capacity);
extern FILE *PDFileOpen(const char *path, const char *mode);
extern int PDFileOpenReadOnly(const char *path);
#ifdef REC2_PLATFORM_SDL3
extern FILE *PDFileOpenOverride(const char *path, const char *mode);
extern int PDFileOpenDescriptor(const char *path, const char *mode);
extern void PDFileCloseDescriptor(int fd);
struct tiff;
extern struct tiff *PDOpenTiff(const char *path, const char *mode);
#endif
extern int PDFileReplace(const char *source, const char *destination);
/* Return the remainder of a virtual path after matching a directory prefix. */
extern const char *PDPathSuffix(const char *path, const char *directory);

extern void *PDLoadHostImage(const char *name);
extern void *PDLookupHostImageSymbol(void *image, const char *name);

#endif
