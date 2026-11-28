/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#ifndef GLREND_BACKEND_H
#define GLREND_BACKEND_H

#include <SDL3/SDL.h>
#include <brender/brender.h>

typedef struct tGLRendBackend tGLRendBackend;

tGLRendBackend *GLRendOpen(SDL_Window *window);
void GLRendClose(tGLRendBackend *backend);
br_error GLRendPresent(tGLRendBackend *backend, const br_device_pixelmap *source);

#endif
