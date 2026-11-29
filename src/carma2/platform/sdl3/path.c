/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include <SDL3/SDL.h>
#include "files.h"

typedef struct tDirectoryListing {
    char path[PD_PATH_CAPACITY];
    SDL_Time modified;
    char **names;
    int count;
} tDirectoryListing;

static tDirectoryListing gDirectoryListings[32];
static unsigned int gNextDirectoryListing;
static SDL_InitState gDirectoryCacheInit;
static SDL_Mutex *gDirectoryCacheLock;

static void MatchComponent(const char *directory, char *name) {
    SDL_PathInfo info;
    tDirectoryListing *listing = NULL;
    const char *match = NULL;
    unsigned int i;
    int j;
    bool reused;

    if (!SDL_GetPathInfo(directory, &info) || info.type != SDL_PATHTYPE_DIRECTORY) {
        return;
    }
    if (SDL_ShouldInit(&gDirectoryCacheInit)) {
        gDirectoryCacheLock = SDL_CreateMutex();
        SDL_SetInitialized(&gDirectoryCacheInit, gDirectoryCacheLock != NULL);
    }
    if (gDirectoryCacheLock == NULL) {
        return;
    }
    SDL_LockMutex(gDirectoryCacheLock);
    for (i = 0; i < SDL_arraysize(gDirectoryListings); i++) {
        if (SDL_strcmp(gDirectoryListings[i].path, directory) == 0) {
            listing = &gDirectoryListings[i];
            break;
        }
    }
    if (listing == NULL) {
        listing = &gDirectoryListings[gNextDirectoryListing];
        gNextDirectoryListing = (gNextDirectoryListing + 1) % SDL_arraysize(gDirectoryListings);
        SDL_strlcpy(listing->path, directory, sizeof(listing->path));
        SDL_free(listing->names);
        listing->names = NULL;
    }
    reused = listing->names != NULL && listing->modified == info.modify_time;
    if (!reused) {
        SDL_free(listing->names);
        listing->names = SDL_GlobDirectory(directory, "*", 0, &listing->count);
        listing->modified = info.modify_time;
    }
    for (;;) {
        for (j = 0; listing->names != NULL && j < listing->count; j++) {
            const char *candidate = listing->names[j];
            if (SDL_strcmp(candidate, name) == 0) {
                match = candidate;
                break;
            }
            if (SDL_strlen(candidate) == SDL_strlen(name) && SDL_strcasecmp(candidate, name) == 0
                    && (match == NULL || SDL_strcmp(candidate, match) < 0)) {
                match = candidate;
            }
        }
        if (match != NULL || !reused) {
            break;
        }
        /* Some filesystems do not update directory timestamps immediately. */
        SDL_free(listing->names);
        listing->names = SDL_GlobDirectory(directory, "*", 0, &listing->count);
        reused = false;
    }
    if (match != NULL) {
        SDL_memcpy(name, match, SDL_strlen(match));
    }
    SDL_UnlockMutex(gDirectoryCacheLock);
}

void PDNormalizePathSeparators(char *path) {
    for (; *path != '\0'; path++) {
        if (*path == '\\') {
            *path = '/';
        }
    }
}

const char *SDL3ResolveHostPath(const char *path, char *resolved, size_t capacity) {
    char *start;
    char *end;
    char *root;
#ifndef REC2_TEST_CASE_PATHS
    SDL_PathInfo info;
#endif

    if (SDL_strlcpy(resolved, path, capacity) >= capacity) {
        return path;
    }
    PDNormalizePathSeparators(resolved);
#ifndef REC2_TEST_CASE_PATHS
    if (SDL_GetPathInfo(resolved, &info)) {
        return resolved;
    }
#endif
    root = resolved;
    /* Preserve a Windows drive prefix. */
    if (root[0] != '\0' && root[1] == ':') {
        root += 2;
    }
    for (start = root; *start != '\0'; start = end) {
        char separator;

        if (*start == '/') {
            end = start + 1;
            continue;
        }
        end = start;
        while (*end != '\0' && *end != '/') {
            end++;
        }
        separator = *end;
        *end = '\0';
#ifndef REC2_TEST_CASE_PATHS
        if (!SDL_GetPathInfo(resolved, &info))
#endif
        {
            if (start == resolved) {
                MatchComponent(".", start);
            } else {
                char directory[PD_PATH_CAPACITY];
                size_t length = start - resolved;

                SDL_memcpy(directory, resolved, length);
                directory[length] = '\0';
                MatchComponent(directory, start);
            }
        }
        *end = separator;
    }
    return resolved;
}

static int IsPathSeparator(char c) {
    return c == '/' || c == '\\';
}

const char *PDPathSuffix(const char *path, const char *directory) {
    while (*directory != '\0') {
        if (IsPathSeparator(*directory)) {
            while (IsPathSeparator(*directory)) {
                directory++;
            }
            if (*directory == '\0' && *path == '\0') {
                break;
            }
            if (!IsPathSeparator(*path)) {
                return NULL;
            }
            while (IsPathSeparator(*path)) {
                path++;
            }
            if (*directory == '\0') {
                return path;
            }
        } else {
            if (SDL_tolower((unsigned char)*path) != SDL_tolower((unsigned char)*directory)) {
                return NULL;
            }
            path++;
            directory++;
        }
    }
    if (*path != '\0' && !IsPathSeparator(*path)) {
        return NULL;
    }
    while (IsPathSeparator(*path)) {
        path++;
    }
    return path;
}

void *PDLoadHostImage(const char *name) {
    char resolved[PD_PATH_CAPACITY];
    const char *path = SDL3ResolveHostPath(name, resolved, sizeof(resolved));

#ifndef SDL_PLATFORM_WINDOWS
    if (SDL_strchr(path, '/') == NULL && SDL_GetPathInfo(path, &(SDL_PathInfo){0})) {
        char local[PD_PATH_CAPACITY];

        if (SDL_snprintf(local, sizeof(local), "./%s", path) < (int)sizeof(local)) {
            SDL_SharedObject *image = SDL_LoadObject(local);
            if (image != NULL) {
                return image;
            }
        }
        /* Preserve the system loader's search for bare library names. */
        path = name;
    }
#endif
    return SDL_LoadObject(path);
}

void *PDLookupHostImageSymbol(void *image, const char *name) {
    return (void *)SDL_LoadFunction(image, name);
}
