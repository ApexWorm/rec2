/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#ifndef GLREND_TYPES_H
#define GLREND_TYPES_H

#include <brender/brender.h>

#define CLUT_SIZE 256

typedef struct br_object_glrend {
    void *dispatch;
    const char *identifier;
} br_object_glrend;

typedef struct br_device_clut_glrend {
    struct br_device_clut_dispatch *dispatch;
    const char *identifier;
    br_colour entries[CLUT_SIZE];
} br_device_clut_glrend;

typedef struct br_device_glrend {
    const struct br_device_dispatch *dispatch;
    const char *identifier;
    br_uint_32 version;
    const char *creator;
    const char *title;
    const char *product;
    const char *product_version;
    void *object_list;
    void *res;
    br_device_clut_glrend *clut;
} br_device_glrend;

typedef struct br_output_facility_glrend {
    struct br_output_facility_dispatch *dispatch;
    const char *identifier;
    void *object_list;
    br_int_32 width;
    br_int_32 height;
    br_int_32 colour_bits;
    br_uint_8 colour_type;
    br_boolean indexed;
    br_boolean fullscreen;
    br_int_32 num_instances;
} br_output_facility_glrend;

#endif
