/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdlib.h>

#include "crash.h"
#include "files.h"
#include "sdl3.h"
#include "sdl3_platform.h"

#include "52-errors.h"
#include "globvars.h"
#include "40-main.h"
#include "61-pedestrn.h"
#include "61-pedestrn-phys.h"

static bool IsMountOption(const char *arg) {
    return SDL_strcasecmp(arg, "-MOUNT") == 0 || SDL_strcasecmp(arg, "-DATA") == 0;
}

int main(int argc, char *argv[]) {
    int i;
    char *path;
    char *write_dir;
    gAFE = 0;
    SetDefaultPedFolderNames();
    for (i = 1; i < argc; i++) {
        if (SDL_strcmp(argv[i], "-NOCUTSCENE") == 0 || SDL_strcmp(argv[i], "-NOCUTSCENES") == 0) {
            gNoCutscenes = 1;
        } else if (SDL_strcmp(argv[i], "-ZOMBIE") == 0) {
            SetZombiePedFolderNames();
        } else if (SDL_strcmp(argv[i], "-BLOOD") == 0) {
            SetBloodPedFolderNames();
        } else if (SDL_strcmp(argv[i], "-ALIEN") == 0) {
            SetAlienPedFolderNames();
        } else if (SDL_strcmp(argv[i], "-AFE") == 0) {
            gAFE = 1;
        } else if (IsMountOption(argv[i])) {
            if (++i == argc || argv[i][0] == '\0') {
                SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Expected a directory or archive after %s", argv[i - 1]);
                return 1;
            }
//        } else if (SDL_strcmp(argv[i], "-SCALEMOUSE") == 0) {
//            gScale_mouse = 1;
        } else {
            dr_dprintf("Unknown argument: \"%s\"", argv[i]);
            return 1;
        }
    }
    path = SDL_GetCurrentDirectory();
    if (path == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_GetCurrentDirectory() failed (%s)", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_GetCurrentDirectory failed", SDL_GetError(), NULL);
        SDL_Quit();
        return 1;
    }
    SDL_strlcpy(gPathNetworkIni, path, SDL_arraysize(gPathNetworkIni));
    write_dir = SDL_GetPrefPath("rec2", "Carmageddon2");
    if (write_dir == NULL || !SDL3FileInit(argv[0], path, write_dir)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
        SDL_free(write_dir);
        SDL_free(path);
        return 1;
    }
    SDL_free(write_dir);
    atexit(SDL3FileQuit);
    if (!SDL3FileMount(path)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
        SDL_free(path);
        return 1;
    }
    SDL_free(path);
    for (i = 1; i < argc; i++) {
        if (IsMountOption(argv[i]) && !SDL3FileMount(argv[++i])) {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
            return 1;
        }
    }
    if (!SDL3FileMountWrites()) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", SDL_GetError());
        return 1;
    }
#if !defined(REC2_MATCHING) && (defined(_WIN32) || defined(__linux__))
    SDL3InstallCrashCapture();
#endif

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Init failed (%s)", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_Init failed", SDL_GetError(), NULL);
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    g_SDL_Window = SDL_CreateWindow("rec2", 640, 480, SDL_WINDOW_OPENGL);
    if (g_SDL_Window == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_CreateWindow failed (%s)", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL_CreateWindow failed", SDL_GetError(), NULL);
        SDL_Quit();
        return 1;
    }
    gHWnd = g_SDL_Window;

    const char* args[] = { "rec2", NULL };

    GameMain(1, args);

    SDL_Quit();
    return 0;
}
