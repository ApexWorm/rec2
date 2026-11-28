/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "loader.h"

#include "core/fw/diag.h"
#include "core/fw/file.h"
#include "core/fw/image.h"
#include "core/fw/resource.h"

#include "br_platform.h"

#ifndef REC2_MATCHING
/* LOCAL DIAGNOSTIC (integ tree only): log the glide calls the original 3dfx_win.bdd makes in traced frames */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

int gDiagGlide_trace;
static int gDiagGlide_lines;
static int gDiagGlide_tris;
static int gDiagGlide_dirty = 1;
static int gDiagGlide_quiet;
static int gDiagGlide_frame;
static int gDiagGlide_downloads;
static char gDiagGlide_last_mark[96];
typedef unsigned int (__stdcall *tDiagGlide_memreq)(unsigned int, const void*);
static tDiagGlide_memreq gDiagGlide_real_grTexTextureMemRequired;
static FILE* gDiagGlide_file;

void DiagGlidePrintf(const char* fmt, ...) {
    va_list ap;

    if (gDiagGlide_file == NULL) {
        gDiagGlide_file = fopen("DIAGGLIDE.TXT", "w");
        if (gDiagGlide_file == NULL) {
            return;
        }
    }
    va_start(ap, fmt);
    vfprintf(gDiagGlide_file, fmt, ap);
    va_end(ap);
    fputc('\n', gDiagGlide_file);
    fflush(gDiagGlide_file);
}

void DiagGlideMark(const char* what) {

    if (gDiagGlide_trace) {
        if (gDiagGlide_tris != 0) {
            DiagGlidePrintf("    (%d triangles)", gDiagGlide_tris);
            gDiagGlide_tris = 0;
        }
        DiagGlidePrintf("-- %s", what);
        gDiagGlide_dirty = 1;
    }
    gDiagGlide_quiet = strncmp(what, "P1", 2) == 0;
    strncpy(gDiagGlide_last_mark, what, sizeof(gDiagGlide_last_mark) - 1);
}

void DiagGlideFrame(int pTrace, const char* what) {

    if (gDiagGlide_trace && gDiagGlide_tris != 0) {
        DiagGlidePrintf("    (%d triangles)", gDiagGlide_tris);
    }
    gDiagGlide_tris = 0;
    gDiagGlide_frame++;
    gDiagGlide_quiet = 0;
    strncpy(gDiagGlide_last_mark, "frame start", sizeof(gDiagGlide_last_mark) - 1);
    gDiagGlide_trace = pTrace;
    gDiagGlide_lines = 0;
    gDiagGlide_dirty = 1;
    if (pTrace) {
        DiagGlidePrintf("==== %s", what);
    }
}

static int DiagGlideOn(void) {

    if (!gDiagGlide_trace || gDiagGlide_quiet || gDiagGlide_lines > 4000) {
        return 0;
    }
    gDiagGlide_lines++;
    if (gDiagGlide_tris != 0) {
        DiagGlidePrintf("    (%d triangles)", gDiagGlide_tris);
        gDiagGlide_tris = 0;
    }
    gDiagGlide_dirty = 1;
    return 1;
}

typedef struct {
    float x, y, z;
    float r, g, b;
    float ooz;
    float a;
    float oow;
    float tmu[3][3];
} tDiagGrVertex;

static void DiagGlideVertex(const char* tag, const tDiagGrVertex* v) {

    DiagGlidePrintf("      %s xy=%.1f,%.1f ooz=%.2f oow=%.4f rgba=%.1f,%.1f,%.1f,%.1f st=%.2f,%.2f tmuoow=%.4f",
        tag, v->x, v->y, v->ooz, v->oow, v->r, v->g, v->b, v->a, v->tmu[0][0], v->tmu[0][1], v->tmu[0][2]);
}

typedef void (__stdcall *tDiagGlide_drawTriangle)(const void*, const void*, const void*);
static tDiagGlide_drawTriangle gDiagGlide_real_grDrawTriangle;

static void __stdcall DiagGlide_grDrawTriangle(const void* a, const void* b, const void* c) {

    if (gDiagGlide_trace) {
        if (gDiagGlide_dirty && !gDiagGlide_quiet && gDiagGlide_lines <= 4000) {
            gDiagGlide_lines += 4;
            DiagGlidePrintf("    grDrawTriangle (first after state change)");
            DiagGlideVertex("a", a);
            DiagGlideVertex("b", b);
            DiagGlideVertex("c", c);
            gDiagGlide_dirty = 0;
        }
        gDiagGlide_tris++;
    }
    gDiagGlide_real_grDrawTriangle(a, b, c);
}
typedef unsigned int (__stdcall *tDiagGlide_grDepthBufferMode)(unsigned int);
static tDiagGlide_grDepthBufferMode gDiagGlide_real_grDepthBufferMode;

static unsigned int __stdcall DiagGlide_grDepthBufferMode(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grDepthBufferMode(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grDepthBufferMode(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grDepthBufferFunction)(unsigned int);
static tDiagGlide_grDepthBufferFunction gDiagGlide_real_grDepthBufferFunction;

static unsigned int __stdcall DiagGlide_grDepthBufferFunction(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grDepthBufferFunction(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grDepthBufferFunction(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grDepthMask)(unsigned int);
static tDiagGlide_grDepthMask gDiagGlide_real_grDepthMask;

static unsigned int __stdcall DiagGlide_grDepthMask(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grDepthMask(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grDepthMask(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grColorMask)(unsigned int, unsigned int);
static tDiagGlide_grColorMask gDiagGlide_real_grColorMask;

static unsigned int __stdcall DiagGlide_grColorMask(unsigned int a0, unsigned int a1) {
    unsigned int r;

    r = gDiagGlide_real_grColorMask(a0, a1);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grColorMask(%#x %#x) = %#x", a0, a1, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grAlphaBlendFunction)(unsigned int, unsigned int, unsigned int, unsigned int);
static tDiagGlide_grAlphaBlendFunction gDiagGlide_real_grAlphaBlendFunction;

static unsigned int __stdcall DiagGlide_grAlphaBlendFunction(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3) {
    unsigned int r;

    r = gDiagGlide_real_grAlphaBlendFunction(a0, a1, a2, a3);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grAlphaBlendFunction(%#x %#x %#x %#x) = %#x", a0, a1, a2, a3, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grAlphaCombine)(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
static tDiagGlide_grAlphaCombine gDiagGlide_real_grAlphaCombine;

static unsigned int __stdcall DiagGlide_grAlphaCombine(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4) {
    unsigned int r;

    r = gDiagGlide_real_grAlphaCombine(a0, a1, a2, a3, a4);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grAlphaCombine(%#x %#x %#x %#x %#x) = %#x", a0, a1, a2, a3, a4, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grAlphaTestReferenceValue)(unsigned int);
static tDiagGlide_grAlphaTestReferenceValue gDiagGlide_real_grAlphaTestReferenceValue;

static unsigned int __stdcall DiagGlide_grAlphaTestReferenceValue(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grAlphaTestReferenceValue(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grAlphaTestReferenceValue(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_guColorCombineFunction)(unsigned int);
static tDiagGlide_guColorCombineFunction gDiagGlide_real_guColorCombineFunction;

static unsigned int __stdcall DiagGlide_guColorCombineFunction(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_guColorCombineFunction(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    guColorCombineFunction(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grTexCombineFunction)(unsigned int, unsigned int);
static tDiagGlide_grTexCombineFunction gDiagGlide_real_grTexCombineFunction;

static unsigned int __stdcall DiagGlide_grTexCombineFunction(unsigned int a0, unsigned int a1) {
    unsigned int r;

    r = gDiagGlide_real_grTexCombineFunction(a0, a1);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grTexCombineFunction(%#x %#x) = %#x", a0, a1, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grConstantColorValue)(unsigned int);
static tDiagGlide_grConstantColorValue gDiagGlide_real_grConstantColorValue;

static unsigned int __stdcall DiagGlide_grConstantColorValue(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grConstantColorValue(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grConstantColorValue(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grChromakeyMode)(unsigned int);
static tDiagGlide_grChromakeyMode gDiagGlide_real_grChromakeyMode;

static unsigned int __stdcall DiagGlide_grChromakeyMode(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grChromakeyMode(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grChromakeyMode(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grChromakeyValue)(unsigned int);
static tDiagGlide_grChromakeyValue gDiagGlide_real_grChromakeyValue;

static unsigned int __stdcall DiagGlide_grChromakeyValue(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grChromakeyValue(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grChromakeyValue(%#x) = %#x", a0, r);
    }
    return r;
}
static void DiagGlideTexInfo(const char* what, unsigned int tmu, unsigned int start, unsigned int evenodd, unsigned int info, int always) {
    const int* ti = (const int*)(uintptr_t)info;
    unsigned int req = 0;

    if (!always && !DiagGlideOn()) {
        return;
    }
    if (ti != NULL && gDiagGlide_real_grTexTextureMemRequired != NULL) {
        req = gDiagGlide_real_grTexTextureMemRequired(evenodd, ti);
    }
    DiagGlidePrintf("    %s tmu=%u start=%#x..%#x eo=%u lod=%d..%d aspect=%d fmt=%d data=%#x  [glide frame %d, %s]", what, tmu, start, start + req, evenodd,
        ti != NULL ? ti[0] : -1, ti != NULL ? ti[1] : -1, ti != NULL ? ti[2] : -1, ti != NULL ? ti[3] : -1, ti != NULL ? (unsigned int)ti[4] : 0,
        gDiagGlide_frame, gDiagGlide_last_mark);
}

typedef unsigned int (__stdcall *tDiagGlide_grTexSource)(unsigned int, unsigned int, unsigned int, unsigned int);
static tDiagGlide_grTexSource gDiagGlide_real_grTexSource;

static unsigned int __stdcall DiagGlide_grTexSource(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3) {
    unsigned int r;

    r = gDiagGlide_real_grTexSource(a0, a1, a2, a3);
    DiagGlideTexInfo("grTexSource", a0, a1, a2, a3, 0);
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_guTexSource)(unsigned int);
static tDiagGlide_guTexSource gDiagGlide_real_guTexSource;

static unsigned int __stdcall DiagGlide_guTexSource(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_guTexSource(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    guTexSource(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grCullMode)(unsigned int);
static tDiagGlide_grCullMode gDiagGlide_real_grCullMode;

static unsigned int __stdcall DiagGlide_grCullMode(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grCullMode(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grCullMode(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grFogMode)(unsigned int);
static tDiagGlide_grFogMode gDiagGlide_real_grFogMode;

static unsigned int __stdcall DiagGlide_grFogMode(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grFogMode(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grFogMode(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grBufferClear)(unsigned int, unsigned int, unsigned int);
static tDiagGlide_grBufferClear gDiagGlide_real_grBufferClear;

static unsigned int __stdcall DiagGlide_grBufferClear(unsigned int a0, unsigned int a1, unsigned int a2) {
    unsigned int r;

    r = gDiagGlide_real_grBufferClear(a0, a1, a2);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grBufferClear(%#x %#x %#x) = %#x", a0, a1, a2, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grLfbLock)(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
static tDiagGlide_grLfbLock gDiagGlide_real_grLfbLock;

static unsigned int __stdcall DiagGlide_grLfbLock(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5) {
    unsigned int r;

    r = gDiagGlide_real_grLfbLock(a0, a1, a2, a3, a4, a5);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grLfbLock(%#x %#x %#x %#x %#x %#x) = %#x", a0, a1, a2, a3, a4, a5, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grLfbUnlock)(unsigned int, unsigned int);
static tDiagGlide_grLfbUnlock gDiagGlide_real_grLfbUnlock;

static unsigned int __stdcall DiagGlide_grLfbUnlock(unsigned int a0, unsigned int a1) {
    unsigned int r;

    r = gDiagGlide_real_grLfbUnlock(a0, a1);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grLfbUnlock(%#x %#x) = %#x", a0, a1, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grTexDownloadMipMap)(unsigned int, unsigned int, unsigned int, unsigned int);
static tDiagGlide_grTexDownloadMipMap gDiagGlide_real_grTexDownloadMipMap;

static unsigned int __stdcall DiagGlide_grTexDownloadMipMap(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3) {
    unsigned int r;

    r = gDiagGlide_real_grTexDownloadMipMap(a0, a1, a2, a3);
    if (gDiagGlide_downloads < 5000) {
        gDiagGlide_downloads++;
        DiagGlideTexInfo("DOWNLOAD", a0, a1, a2, a3, 1);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grTexDownloadTable)(unsigned int, unsigned int, unsigned int);
static tDiagGlide_grTexDownloadTable gDiagGlide_real_grTexDownloadTable;

static unsigned int __stdcall DiagGlide_grTexDownloadTable(unsigned int a0, unsigned int a1, unsigned int a2) {
    unsigned int r;

    r = gDiagGlide_real_grTexDownloadTable(a0, a1, a2);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grTexDownloadTable(%#x %#x %#x) = %#x", a0, a1, a2, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grTexFilterMode)(unsigned int, unsigned int, unsigned int);
static tDiagGlide_grTexFilterMode gDiagGlide_real_grTexFilterMode;

static unsigned int __stdcall DiagGlide_grTexFilterMode(unsigned int a0, unsigned int a1, unsigned int a2) {
    unsigned int r;

    r = gDiagGlide_real_grTexFilterMode(a0, a1, a2);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grTexFilterMode(%#x %#x %#x) = %#x", a0, a1, a2, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grTexClampMode)(unsigned int, unsigned int, unsigned int);
static tDiagGlide_grTexClampMode gDiagGlide_real_grTexClampMode;

static unsigned int __stdcall DiagGlide_grTexClampMode(unsigned int a0, unsigned int a1, unsigned int a2) {
    unsigned int r;

    r = gDiagGlide_real_grTexClampMode(a0, a1, a2);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grTexClampMode(%#x %#x %#x) = %#x", a0, a1, a2, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grTexMipMapMode)(unsigned int, unsigned int, unsigned int);
static tDiagGlide_grTexMipMapMode gDiagGlide_real_grTexMipMapMode;

static unsigned int __stdcall DiagGlide_grTexMipMapMode(unsigned int a0, unsigned int a1, unsigned int a2) {
    unsigned int r;

    r = gDiagGlide_real_grTexMipMapMode(a0, a1, a2);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grTexMipMapMode(%#x %#x %#x) = %#x", a0, a1, a2, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grHints)(unsigned int, unsigned int);
static tDiagGlide_grHints gDiagGlide_real_grHints;

static unsigned int __stdcall DiagGlide_grHints(unsigned int a0, unsigned int a1) {
    unsigned int r;

    r = gDiagGlide_real_grHints(a0, a1);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grHints(%#x %#x) = %#x", a0, a1, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grRenderBuffer)(unsigned int);
static tDiagGlide_grRenderBuffer gDiagGlide_real_grRenderBuffer;

static unsigned int __stdcall DiagGlide_grRenderBuffer(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grRenderBuffer(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grRenderBuffer(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grBufferSwap)(unsigned int);
static tDiagGlide_grBufferSwap gDiagGlide_real_grBufferSwap;

static unsigned int __stdcall DiagGlide_grBufferSwap(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grBufferSwap(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grBufferSwap(%#x) = %#x", a0, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grLfbWriteRegion)(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
static tDiagGlide_grLfbWriteRegion gDiagGlide_real_grLfbWriteRegion;

static unsigned int __stdcall DiagGlide_grLfbWriteRegion(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, unsigned int a5, unsigned int a6, unsigned int a7) {
    unsigned int r;

    r = gDiagGlide_real_grLfbWriteRegion(a0, a1, a2, a3, a4, a5, a6, a7);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grLfbWriteRegion(%#x %#x %#x %#x %#x %#x %#x %#x) = %#x", a0, a1, a2, a3, a4, a5, a6, a7, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grConstantColorValue4)(unsigned int, unsigned int, unsigned int, unsigned int);
static tDiagGlide_grConstantColorValue4 gDiagGlide_real_grConstantColorValue4;

static unsigned int __stdcall DiagGlide_grConstantColorValue4(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3) {
    unsigned int r;

    r = gDiagGlide_real_grConstantColorValue4(a0, a1, a2, a3);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grConstantColorValue4(%#x %#x %#x %#x) = %#x", a0, a1, a2, a3, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grDrawLine)(unsigned int, unsigned int);
static tDiagGlide_grDrawLine gDiagGlide_real_grDrawLine;

static unsigned int __stdcall DiagGlide_grDrawLine(unsigned int a0, unsigned int a1) {
    unsigned int r;

    r = gDiagGlide_real_grDrawLine(a0, a1);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grDrawLine(%#x %#x) = %#x", a0, a1, r);
    }
    return r;
}
typedef unsigned int (__stdcall *tDiagGlide_grDrawPoint)(unsigned int);
static tDiagGlide_grDrawPoint gDiagGlide_real_grDrawPoint;

static unsigned int __stdcall DiagGlide_grDrawPoint(unsigned int a0) {
    unsigned int r;

    r = gDiagGlide_real_grDrawPoint(a0);
    if (DiagGlideOn()) {
        DiagGlidePrintf("    grDrawPoint(%#x) = %#x", a0, r);
    }
    return r;
}
static void* DiagGlideWrap(const char* dll, const char* sym, void* real) {
    char name[64];
    const char* at;
    size_t len;

    if (dll == NULL || sym == NULL || (strncmp(dll, "glide", 5) != 0 && strncmp(dll, "GLIDE", 5) != 0)) {
        return real;
    }
    if (sym[0] == '_') {
        sym++;
    }
    at = strchr(sym, '@');
    len = at != NULL ? (size_t)(at - sym) : strlen(sym);
    if (len >= sizeof(name)) {
        return real;
    }
    memcpy(name, sym, len);
    name[len] = '\0';
    if (strcmp(name, "grTexTextureMemRequired") == 0) {
        gDiagGlide_real_grTexTextureMemRequired = (tDiagGlide_memreq)real;
        return real;
    }
    if (strcmp(name, "grDrawTriangle") == 0) {
        gDiagGlide_real_grDrawTriangle = (tDiagGlide_drawTriangle)real;
        return (void*)DiagGlide_grDrawTriangle;
    }
    if (strcmp(name, "grDepthBufferMode") == 0) {
        gDiagGlide_real_grDepthBufferMode = (tDiagGlide_grDepthBufferMode)real;
        return (void*)DiagGlide_grDepthBufferMode;
    }
    if (strcmp(name, "grDepthBufferFunction") == 0) {
        gDiagGlide_real_grDepthBufferFunction = (tDiagGlide_grDepthBufferFunction)real;
        return (void*)DiagGlide_grDepthBufferFunction;
    }
    if (strcmp(name, "grDepthMask") == 0) {
        gDiagGlide_real_grDepthMask = (tDiagGlide_grDepthMask)real;
        return (void*)DiagGlide_grDepthMask;
    }
    if (strcmp(name, "grColorMask") == 0) {
        gDiagGlide_real_grColorMask = (tDiagGlide_grColorMask)real;
        return (void*)DiagGlide_grColorMask;
    }
    if (strcmp(name, "grAlphaBlendFunction") == 0) {
        gDiagGlide_real_grAlphaBlendFunction = (tDiagGlide_grAlphaBlendFunction)real;
        return (void*)DiagGlide_grAlphaBlendFunction;
    }
    if (strcmp(name, "grAlphaCombine") == 0) {
        gDiagGlide_real_grAlphaCombine = (tDiagGlide_grAlphaCombine)real;
        return (void*)DiagGlide_grAlphaCombine;
    }
    if (strcmp(name, "grAlphaTestReferenceValue") == 0) {
        gDiagGlide_real_grAlphaTestReferenceValue = (tDiagGlide_grAlphaTestReferenceValue)real;
        return (void*)DiagGlide_grAlphaTestReferenceValue;
    }
    if (strcmp(name, "guColorCombineFunction") == 0) {
        gDiagGlide_real_guColorCombineFunction = (tDiagGlide_guColorCombineFunction)real;
        return (void*)DiagGlide_guColorCombineFunction;
    }
    if (strcmp(name, "grTexCombineFunction") == 0) {
        gDiagGlide_real_grTexCombineFunction = (tDiagGlide_grTexCombineFunction)real;
        return (void*)DiagGlide_grTexCombineFunction;
    }
    if (strcmp(name, "grConstantColorValue") == 0) {
        gDiagGlide_real_grConstantColorValue = (tDiagGlide_grConstantColorValue)real;
        return (void*)DiagGlide_grConstantColorValue;
    }
    if (strcmp(name, "grChromakeyMode") == 0) {
        gDiagGlide_real_grChromakeyMode = (tDiagGlide_grChromakeyMode)real;
        return (void*)DiagGlide_grChromakeyMode;
    }
    if (strcmp(name, "grChromakeyValue") == 0) {
        gDiagGlide_real_grChromakeyValue = (tDiagGlide_grChromakeyValue)real;
        return (void*)DiagGlide_grChromakeyValue;
    }
    if (strcmp(name, "grTexSource") == 0) {
        gDiagGlide_real_grTexSource = (tDiagGlide_grTexSource)real;
        return (void*)DiagGlide_grTexSource;
    }
    if (strcmp(name, "guTexSource") == 0) {
        gDiagGlide_real_guTexSource = (tDiagGlide_guTexSource)real;
        return (void*)DiagGlide_guTexSource;
    }
    if (strcmp(name, "grCullMode") == 0) {
        gDiagGlide_real_grCullMode = (tDiagGlide_grCullMode)real;
        return (void*)DiagGlide_grCullMode;
    }
    if (strcmp(name, "grFogMode") == 0) {
        gDiagGlide_real_grFogMode = (tDiagGlide_grFogMode)real;
        return (void*)DiagGlide_grFogMode;
    }
    if (strcmp(name, "grBufferClear") == 0) {
        gDiagGlide_real_grBufferClear = (tDiagGlide_grBufferClear)real;
        return (void*)DiagGlide_grBufferClear;
    }
    if (strcmp(name, "grLfbLock") == 0) {
        gDiagGlide_real_grLfbLock = (tDiagGlide_grLfbLock)real;
        return (void*)DiagGlide_grLfbLock;
    }
    if (strcmp(name, "grLfbUnlock") == 0) {
        gDiagGlide_real_grLfbUnlock = (tDiagGlide_grLfbUnlock)real;
        return (void*)DiagGlide_grLfbUnlock;
    }
    if (strcmp(name, "grTexDownloadMipMap") == 0) {
        gDiagGlide_real_grTexDownloadMipMap = (tDiagGlide_grTexDownloadMipMap)real;
        return (void*)DiagGlide_grTexDownloadMipMap;
    }
    if (strcmp(name, "grTexDownloadTable") == 0) {
        gDiagGlide_real_grTexDownloadTable = (tDiagGlide_grTexDownloadTable)real;
        return (void*)DiagGlide_grTexDownloadTable;
    }
    if (strcmp(name, "grTexFilterMode") == 0) {
        gDiagGlide_real_grTexFilterMode = (tDiagGlide_grTexFilterMode)real;
        return (void*)DiagGlide_grTexFilterMode;
    }
    if (strcmp(name, "grTexClampMode") == 0) {
        gDiagGlide_real_grTexClampMode = (tDiagGlide_grTexClampMode)real;
        return (void*)DiagGlide_grTexClampMode;
    }
    if (strcmp(name, "grTexMipMapMode") == 0) {
        gDiagGlide_real_grTexMipMapMode = (tDiagGlide_grTexMipMapMode)real;
        return (void*)DiagGlide_grTexMipMapMode;
    }
    if (strcmp(name, "grHints") == 0) {
        gDiagGlide_real_grHints = (tDiagGlide_grHints)real;
        return (void*)DiagGlide_grHints;
    }
    if (strcmp(name, "grRenderBuffer") == 0) {
        gDiagGlide_real_grRenderBuffer = (tDiagGlide_grRenderBuffer)real;
        return (void*)DiagGlide_grRenderBuffer;
    }
    if (strcmp(name, "grBufferSwap") == 0) {
        gDiagGlide_real_grBufferSwap = (tDiagGlide_grBufferSwap)real;
        return (void*)DiagGlide_grBufferSwap;
    }
    if (strcmp(name, "grLfbWriteRegion") == 0) {
        gDiagGlide_real_grLfbWriteRegion = (tDiagGlide_grLfbWriteRegion)real;
        return (void*)DiagGlide_grLfbWriteRegion;
    }
    if (strcmp(name, "grConstantColorValue4") == 0) {
        gDiagGlide_real_grConstantColorValue4 = (tDiagGlide_grConstantColorValue4)real;
        return (void*)DiagGlide_grConstantColorValue4;
    }
    if (strcmp(name, "grDrawLine") == 0) {
        gDiagGlide_real_grDrawLine = (tDiagGlide_grDrawLine)real;
        return (void*)DiagGlide_grDrawLine;
    }
    if (strcmp(name, "grDrawPoint") == 0) {
        gDiagGlide_real_grDrawPoint = (tDiagGlide_grDrawPoint)real;
        return (void*)DiagGlide_grDrawPoint;
    }
    return real;
}
#endif

#define IMAGE_DOS_SIGNATURE                 0x5A4D      /* MZ */
#define IMAGE_NT_SIGNATURE                  0x00004550  /* PE00 */
#define IMAGE_FILE_MACHINE_I386              0x014c     /* Intel 386. */

#define IMAGE_FILE_RELOCS_STRIPPED           0x0001  /* Relocation info stripped from file. */
#define IMAGE_FILE_EXECUTABLE_IMAGE          0x0002  /* File is executable  (i.e. no unresolved external references). */
#define IMAGE_FILE_32BIT_MACHINE             0x0100  /* 32 bit word machine. */

#define DIRECTORY_EXPORT 0
#define DIRECTORY_IMPORT 1
#define DIRECTORY_BASERELOC 5

#define IMAGE_REL_BASED_ABSOLUTE              0
#define IMAGE_REL_BASED_HIGH                  1
#define IMAGE_REL_BASED_LOW                   2
#define IMAGE_REL_BASED_HIGHLOW               3

#define IMAGE_SECTION_FLAG_MEM_EXECUTE      0x20000000  /* Section is executable. */
#define IMAGE_SECTION_FLAG_MEM_READ         0x40000000  /* Section is readable. */
#define IMAGE_SECTION_FLAG_MEM_WRITE        0x80000000  /* Section is writeable. */

#define READ_BLOCK(var, fh) \
    do { \
        if (BrFileRead(&(var), 1, sizeof(var),(fh)) != sizeof(var)) { \
            return NULL; \
        }; \
    } while (0)
#define ENTRY_TYPE(e) ((e) >> 12)
#define ENTRY_OFFSET(e) ((e) & 0xfff)

// FUNCTION: CARMA2_HW 0x00530e70
// FUNCTION: CARMA2_SW 0x0052c510
// FUNCTION: CARMA2_CHEAT 0x00536a60
br_image* C2_HOOK_STDCALL ImageLoad(const char* name) {
    void* fh;
	int mode = BR_FS_MODE_BINARY;
	struct msdos_header dos_header;
	struct coff_header coff_header;
	struct nt_optional_header nt_header;
	struct section_header section_header;
	br_uint_32 pe;
	br_image* img;
	br_uint_8* arena_base;
	int arena_size, arena_align;
	int i;
	br_uint_32 offset;
	unsigned int n;

	fh = BrFileOpenRead(name, 0, NULL, &mode);
	if (fh == NULL) {
        return NULL;
    }

    C2_HOOK_BUG_ON(sizeof(dos_header) != 0x40);
	READ_BLOCK(dos_header, fh);
	if (dos_header.magic != IMAGE_DOS_SIGNATURE) {
        return NULL;
    }
	if (dos_header.new_header_offset < sizeof(dos_header)) {
        return NULL;
    }

	BrFileAdvance(dos_header.new_header_offset - sizeof(dos_header), fh);

    C2_HOOK_BUG_ON(sizeof(pe) != 0x4);
	READ_BLOCK(pe, fh);
	if (pe != IMAGE_NT_SIGNATURE) {
        return NULL;
    }

    C2_HOOK_BUG_ON(sizeof(coff_header) != 0x14);
	READ_BLOCK(coff_header, fh);
	if (coff_header.machine != IMAGE_FILE_MACHINE_I386) {
        return NULL;
    }
	if (coff_header.flags & IMAGE_FILE_RELOCS_STRIPPED) {
        return NULL;
    }
    if (!(coff_header.flags & IMAGE_FILE_EXECUTABLE_IMAGE)) {
        return NULL;
    }
	if (!(coff_header.flags & IMAGE_FILE_32BIT_MACHINE)) {
        return NULL;
    }
	if (coff_header.opt_header_size != sizeof(nt_header)) {
        return NULL;
    }

    C2_HOOK_BUG_ON(sizeof(nt_header) != 0xe0);
	READ_BLOCK(nt_header, fh);

    C2_HOOK_BUG_ON(sizeof(br_image) != 0x40);
	img = BrResAllocate(NULL, sizeof(br_image), BR_MEMORY_IMAGE);

	img->type = BR_IMG_FRAMEWORK;

#ifndef REC2_MATCHING
    C2_HOOK_BUG_ON(sizeof(br_image_section) != 0x18);
#endif
	img->sections = BrResAllocate(img, sizeof(br_image_section) * coff_header.n_sections, BR_MEMORY_IMAGE_SECTIONS);

	if (nt_header.section_alignment & (nt_header.section_alignment - 1)) {
        return NULL;
    }

	for (i = 0; i < coff_header.n_sections; i++) {
        C2_HOOK_BUG_ON(sizeof(section_header) != 0x28);
		READ_BLOCK(section_header, fh);

		img->sections[i].name		 = BrResStrDup(img, section_header.section_name);
		img->sections[i].mem_offset	 = section_header.rva;
		img->sections[i].mem_size	 = section_header.virtual_size;
		img->sections[i].data_size 	 = section_header.data_size;
		img->sections[i].data_offset = section_header.data_offset;
#ifdef BRENDER_FIX_BUGS
		img->sections[i].flags       = section_header.flags;  /* Added by rec2 */
#endif /* BRENDER_FIX_BUGS */
	}

	arena_size = nt_header.image_size;
	arena_align = nt_header.section_alignment;

	arena_base = BrResAllocate(img, arena_size + (arena_align - 1), BR_MEMORY_IMAGE_ARENA);
	arena_base = (br_uint_8*) (((uintptr_t)arena_base+arena_align - 1) & (~(arena_align - 1)));

    C2_HOOK_BUG_ON(sizeof(pe) + sizeof(coff_header) + sizeof(nt_header) != 0xf8);
    C2_HOOK_BUG_ON(sizeof(section_header) != 0x28);
	offset = dos_header.new_header_offset + sizeof(pe) + sizeof(coff_header) + sizeof(nt_header) + coff_header.n_sections * sizeof(section_header);

	for (i = 0; i < coff_header.n_sections; i++) {

		if (img->sections[i].data_offset == 0) {
            continue;
        }
        if (img->sections[i].data_size == 0) {
            continue;
        }
		if (offset > img->sections[i].data_offset) {
            return NULL;
        }
		BrFileAdvance(img->sections[i].data_offset - offset, fh);

		img->sections[i].base = arena_base + img->sections[i].mem_offset;

		if ((br_uint_32)BrFileRead(img->sections[i].base, 1, img->sections[i].data_size, fh) != img->sections[i].data_size) {
            return NULL;
        }

		offset = img->sections[i].data_offset + img->sections[i].data_size;
	}

	BrFileClose(fh);

	if (nt_header.directories[DIRECTORY_EXPORT].size != 0) {
		struct export_directory* ed;

		ed = (export_directory*)(arena_base + nt_header.directories[DIRECTORY_EXPORT].rva);

		img->identifier = BrResStrDup(img, (char*)(arena_base + ed->name));  /* BrResStrDup added by rec2 */
		img->ordinal_base = ed->ordinal_base;
		img->n_functions = ed->n_entries;
		img->functions = (void**)(arena_base + ed->export_table);
		img->n_names = ed->n_names;
		img->names = (const char**)(arena_base + ed->name_table);
		img->name_ordinals = (br_uint_16*)(arena_base + ed->ordinal_table);

		for (n = 0; n < img->n_functions; n++) {
            img->functions[n] = (void*)((br_uint_32)img->functions[n] + arena_base);
        }

		for (n = 0; n < img->n_names; n++) {
            img->names[n] = (char*)((br_uint_32)img->names[n] + arena_base);
        }
	}

	if (nt_header.directories[DIRECTORY_IMPORT].size != 0) {
		struct import_directory* id;
		void** at;
		br_uint_32* lt;
		br_image* import_img;

		n = 0;
		for (id = (import_directory*)(arena_base + nt_header.directories[DIRECTORY_IMPORT].rva); id->lookup_table != 0; id++) {
            n += 1;
        }

		img->imports = BrResAllocate(img, n * sizeof(br_image*), BR_MEMORY_IMAGE_NAMES);
		img->n_imports = n;

		for (n = 0, id = (import_directory*)(arena_base + nt_header.directories[DIRECTORY_IMPORT].rva); id->lookup_table != 0; id++, n++) {

			import_img = BrImageReference((char*)(id->name + arena_base));
			if (import_img == NULL) {
				BrFailure("Could not reference image %s", (char*)(id->name + arena_base));
				return NULL;
			}

			img->imports[n] = import_img;

			at = (void**)(arena_base + id->address_table);

			for (lt = (br_uint_32*)(arena_base + id->lookup_table); *lt != 0; lt++, at++) {
				if (*lt & 0x80000000) {
                    *at = BrImageLookupOrdinal(import_img, *lt & 0x7fffffff);
                }
                if (*at == NULL) {
                    BrFailure("Could not resolve imported ordinal %s:%d", (char *)(id->name + arena_base), *lt & 0x7fffffff);
                    return NULL;
                } else {
					*at = BrImageLookupName(import_img, (char*)(*lt + arena_base + 2), *((br_uint_16*)(*lt + arena_base)));
    				if (*at == NULL) {
                        BrFailure("Could not resolve imported symbol %s:%s (%d)",
		        			(char*)(id->name + arena_base),
	    					(char*)(*lt+arena_base + 2),
                            *((br_uint_16*)(*lt + arena_base)));
					    return NULL;
       				}
#ifndef REC2_MATCHING
					*at = DiagGlideWrap((char*)(id->name + arena_base), (char*)(*lt + arena_base + 2), *at);
#endif
                }
			}
		}
	}

	if ((uintptr_t)arena_base != (uintptr_t)nt_header.image_base && nt_header.directories[DIRECTORY_BASERELOC].size != 0) {
		basereloc_header* header;
		br_uint_16* entry;
		br_uint_8* fixup;
		br_int_32 delta;
		br_int_16 delta_h, delta_l;

		offset = 0;
		delta = (uintptr_t)arena_base - nt_header.image_base;
		delta_h = (br_uint_16)(delta >> 16);
		delta_l = (br_uint_16)(delta & 0xFFFF);

		while (offset < nt_header.directories[DIRECTORY_BASERELOC].size) {
			header = (basereloc_header*)(nt_header.directories[DIRECTORY_BASERELOC].rva + arena_base + offset);
			offset += header->size;

            C2_HOOK_BUG_ON(sizeof(basereloc_header) != 8);

			for (n = 0, entry = (br_uint_16*)(header + 1); n < (header->size - sizeof(basereloc_header)) / sizeof(br_uint_16); n++, entry++) {

				fixup = ENTRY_OFFSET(*entry) + header->rva + arena_base;

				if (fixup >= arena_base + arena_size) {
                    return NULL;
                }

				switch (ENTRY_TYPE(*entry)) {
				case IMAGE_REL_BASED_ABSOLUTE:
					break;

				case IMAGE_REL_BASED_HIGH:
					*(br_int_16*)fixup += delta_h;
					break;

				case IMAGE_REL_BASED_LOW:
					*(br_int_16*)fixup += delta_l;
					break;

				case IMAGE_REL_BASED_HIGHLOW:
					*(br_int_32*)fixup += delta;
					break;

				default:
					return NULL;
				}
			}
		}
	}

#ifdef BRENDER_FIX_BUGS
    /* Added by rec2: fixes DEP */
    for (i = 0; i < coff_header.n_sections; i++) {
        br_uint_32 map_flags = 0;
        if (img->sections[i].flags & IMAGE_SECTION_FLAG_MEM_EXECUTE) {
            map_flags |= kMemory_section_executable;
        }
        if (img->sections[i].flags & IMAGE_SECTION_FLAG_MEM_READ) {
            map_flags |= kMemory_section_read;
        }
        if (img->sections[i].flags & IMAGE_SECTION_FLAG_MEM_WRITE) {
            map_flags |= kMemory_section_write;
        }
        PDMapImageSection(img->sections[i].base, img->sections[i].mem_size, map_flags);
    }
#endif /* BRENDER_FIX_BUGS */

	return img;
}
