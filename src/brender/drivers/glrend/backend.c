/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "backend.h"

#include <SDL3/SDL_opengl.h>

struct tGLRendBackend {
    SDL_Window *window;
    SDL_GLContext context;
    void (APIENTRY *disable)(GLenum cap);
    void (APIENTRY *viewport)(GLint x, GLint y, GLsizei width, GLsizei height);
    void (APIENTRY *raster_pos)(GLfloat x, GLfloat y);
    void (APIENTRY *pixel_store)(GLenum name, GLint value);
    void (APIENTRY *pixel_zoom)(GLfloat x, GLfloat y);
    void (APIENTRY *draw_pixels)(GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels);
};

#define LOAD_GL(member, symbol) do {                         \
    backend->member = (void *)SDL_GL_GetProcAddress(#symbol); \
    if (backend->member == NULL) {                           \
        GLRendClose(backend);                                \
        return NULL;                                         \
    }                                                        \
} while (0)

tGLRendBackend *GLRendOpen(SDL_Window *window) {
    tGLRendBackend *backend = SDL_calloc(1, sizeof(*backend));

    if (backend == NULL) {
        return NULL;
    }
    backend->window = window;
    backend->context = SDL_GL_CreateContext(window);
    if (backend->context == NULL) {
        GLRendClose(backend);
        return NULL;
    }
    LOAD_GL(disable, glDisable);
    LOAD_GL(viewport, glViewport);
    LOAD_GL(raster_pos, glRasterPos2f);
    LOAD_GL(pixel_store, glPixelStorei);
    LOAD_GL(pixel_zoom, glPixelZoom);
    LOAD_GL(draw_pixels, glDrawPixels);
    return backend;
}

void GLRendClose(tGLRendBackend *backend) {
    if (backend->context != NULL) {
        SDL_GL_DestroyContext(backend->context);
    }
    SDL_free(backend);
}

br_error GLRendPresent(tGLRendBackend *backend, const br_device_pixelmap *source) {
    int width;
    int height;
    const br_uint_8 *pixels;

    if (source->pm_type != BR_PMT_RGB_565 || source->pm_pixels == NULL
        || source->pm_width == 0 || source->pm_height == 0 || source->pm_row_bytes <= 0) {
        return 0x1002;
    }
    if (!SDL_GL_MakeCurrent(backend->window, backend->context)
        || !SDL_GetWindowSizeInPixels(backend->window, &width, &height)) {
        return 0x1002;
    }
    pixels = (const br_uint_8 *)source->pm_pixels
        + source->pm_base_y * source->pm_row_bytes + source->pm_base_x * 2;

    backend->viewport(0, 0, width, height);
    backend->disable(GL_DEPTH_TEST);
    backend->disable(GL_BLEND);
    backend->pixel_store(GL_UNPACK_ALIGNMENT, 1);
    backend->pixel_store(GL_UNPACK_ROW_LENGTH, source->pm_row_bytes / 2);
    backend->raster_pos(-1.0f, 1.0f);
    backend->pixel_zoom((float)width / source->pm_width, -(float)height / source->pm_height);
    backend->draw_pixels(source->pm_width, source->pm_height, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, pixels);
    backend->pixel_zoom(1.0f, 1.0f);
    backend->pixel_store(GL_UNPACK_ROW_LENGTH, 0);
    return SDL_GL_SwapWindow(backend->window) ? 0 : 0x1002;
}
