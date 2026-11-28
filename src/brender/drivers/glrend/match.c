/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "match.h"

#include "backend.h"
#include "drivers/softrend/types.h"

#include <stdarg.h>

static void C2_HOOK_CDECL RenderPrimitive(brp_block *block, ...) {
    const br_primitive_state_glrend *state = (const br_primitive_state_glrend *)
        ((const char *)block - offsetof(br_primitive_state_glrend, block));
    brp_vertex *vertices[3];
    int count = block->type == BRT_TRIANGLE ? 3 : block->type == BRT_LINE ? 2 : 1;
    va_list args;
    int i;

    va_start(args, block);
    for (i = 0; i < count; i++) {
        vertices[i] = va_arg(args, brp_vertex *);
    }
    va_end(args);
    GLRendDraw(state, vertices, count, block->constant_components != 0);
}

br_error C2_HOOK_CDECL _M_br_primitive_state_glrend_renderBegin(br_primitive_state_glrend *self,
    brp_block **block, br_boolean *block_changed, br_boolean *ranges_changed, br_boolean no_render, br_token type) {
    brp_block *primitive = &self->block;
    br_uint_32 flags = self->prim.flags;
    br_uint_32 vertex = CM_SX | CM_SY | CM_SZ;
    br_uint_32 constant = 0;
    br_uint_32 block_flags = 0;
    bool textured = self->prim.colour_map != NULL;

    if (self->out.pixelmap == NULL || (type != BRT_TRIANGLE && type != BRT_LINE && type != BRT_POINT)) {
        return 0xa005;
    }
    if (textured) {
        const br_device_pixelmap *texture = self->prim.colour_map->source;

        vertex |= CM_U | CM_V;
        if (flags & PRIMF_PERSPECTIVE) {
            vertex |= CM_W;
        }
        if (texture != NULL && (texture->pm_type == BR_PMT_RGBA_4444 || texture->pm_type == BR_PMT_ARGB_1555)) {
            block_flags |= BR_PRIMF_BLENDED;
        }
    }
    if (flags & PRIMF_BLEND) {
        block_flags |= BR_PRIMF_BLENDED;
    }
    if (!textured || (flags & PRIMF_MODULATE)) {
        if (flags & PRIMF_SMOOTH) {
            vertex |= CM_R | CM_G | CM_B;
        } else {
            constant = CM_R | CM_G | CM_B;
        }
    }

    *block_changed = primitive->type != type || primitive->flags != block_flags
        || primitive->vertex_components != vertex || primitive->constant_components != constant;
    *ranges_changed = self->cache.timestamp_out != self->out.timestamp;
    primitive->render = RenderPrimitive;
    primitive->type = type;
    primitive->flags = block_flags;
    primitive->vertex_components = vertex;
    primitive->constant_components = constant;
    primitive->convert_mask_f = (1 << C_SX) | (1 << C_SY) | (1 << C_SZ)
        | (1 << C_U) | (1 << C_V) | (1 << C_W) | (1 << C_R) | (1 << C_G) | (1 << C_B);
    primitive->constant_mask = constant;
    self->cache.last_type = type;
    self->cache.timestamp_out = self->out.timestamp;
    self->cache.timestamp_prim = self->prim.timestamp;
    *block = primitive;
    if (no_render) {
        return 0;
    }
    return GLRendRenderBegin(self);
}

br_error C2_HOOK_CDECL _M_br_primitive_state_glrend_renderEnd(br_primitive_state_glrend *self, brp_block *block) {
    /* The primitive library flush hands the rendered pixels back to BRender. */
    return 0;
}

br_error C2_HOOK_CDECL _M_br_primitive_state_glrend_rangesQueryF(br_primitive_state_glrend *self,
    br_float *offset, br_float *scale, br_int_32 max_comp) {
    const br_device_pixelmap *target = self->out.pixelmap;
    br_float offsets[NUM_COMPONENTS] = { 0 };
    br_float scales[NUM_COMPONENTS] = { 0 };
    int i;

    if (target == NULL || max_comp < 0 || max_comp > NUM_COMPONENTS) {
        return 0xa001;
    }
    for (i = 0; i < NUM_COMPONENTS; i++) {
        scales[i] = 1.0f;
    }
    offsets[C_SX] = target->pm_base_x + target->pm_width / 2.0f;
    scales[C_SX] = target->pm_width / 2.0f;
    offsets[C_SY] = target->pm_base_y + target->pm_height / 2.0f;
    scales[C_SY] = -target->pm_height / 2.0f;
    offsets[C_SZ] = 32767.0f;
    scales[C_SZ] = -32767.0f;
    scales[C_R] = scales[C_G] = scales[C_B] = scales[C_I] = 255.0f;
    for (i = 0; i < max_comp; i++) {
        offset[i] = offsets[i];
        scale[i] = scales[i];
    }
    return 0;
}

br_error C2_HOOK_CDECL _M_br_primitive_state_glrend_rangesQueryX(br_primitive_state_glrend *self,
    br_fixed_ls *offset, br_fixed_ls *scale, br_int_32 max_comp) {
    br_float offsets[NUM_COMPONENTS];
    br_float scales[NUM_COMPONENTS];
    br_error result;
    int i;

    result = _M_br_primitive_state_glrend_rangesQueryF(self, offsets, scales, max_comp);
    if (result != 0) {
        return result;
    }
    for (i = 0; i < max_comp; i++) {
        offset[i] = BrFloatToFixed(offsets[i]);
        scale[i] = BrFloatToFixed(scales[i]);
    }
    return 0;
}
