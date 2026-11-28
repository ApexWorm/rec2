/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

/*
 * Windowed mode for the HW edition (not in the original game).
 *
 * The original D3D.BDD driver hard-codes a fullscreen setup: it calls
 * SetCooperativeLevel(DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN), SetDisplayMode(640x480x16),
 * creates a flipping primary surface and moves the game window over the whole screen.
 * The driver gets DirectDraw through LoadLibraryA("DDRAW") + GetProcAddress("DirectDrawCreate"),
 * and it is loaded by our own BRender image loader, so its import table is ours to patch:
 * - GetProcAddress hands the driver a DirectDrawCreate that wraps the IDirectDraw object.
 *   The wrapper turns the cooperative level into DDSCL_NORMAL, ignores mode changes,
 *   reports a single 640x480x16 mode and replaces the flipping primary surface by a
 *   16-bit off-screen render target. Flip copies that surface into the window with GDI.
 * - MoveWindow on the game window is ignored, so the window keeps its size and position.
 * Everything else (D3D devices, textures, Z buffer) is the driver's own code on real objects.
 */

#include "win32_windowed.h"

#ifdef REC2_WINDOWED_MODE

#include "win32.h"

#include "52-errors.h"

#include <brender/brender.h>

#include <ddraw.h>
#include <stdlib.h>
#include <string.h>

#define WINDOWED_GAME_WIDTH 640
#define WINDOWED_GAME_HEIGHT 480

extern br_image* C2_HOOK_CDECL BrImageReference(const char* name);

typedef HRESULT(WINAPI tDirectDrawCreate_fn)(GUID* lpGUID, LPDIRECTDRAW* lplpDD, IUnknown* pUnkOuter);
typedef FARPROC(WINAPI tGetProcAddress_fn)(HMODULE hModule, LPCSTR lpProcName);
typedef BOOL(WINAPI tMoveWindow_fn)(HWND hWnd, int X, int Y, int nWidth, int nHeight, BOOL bRepaint);
typedef HRESULT(WINAPI tDwmFlush_fn)(void);

int gPD_windowed;

static int gWindowed_client_width = WINDOWED_GAME_WIDTH;
static int gWindowed_client_height = WINDOWED_GAME_HEIGHT;
static int gWindowed_mouse_clipped;

static tGetProcAddress_fn* gReal_GetProcAddress;
static tMoveWindow_fn* gReal_MoveWindow;
static tDirectDrawCreate_fn* gReal_DirectDrawCreate;
static tDwmFlush_fn* gDwmFlush;

typedef struct tWindowed_dd {
    IDirectDrawVtbl* lpVtbl;
    IDirectDraw* real;
} tWindowed_dd;

typedef struct tWindowed_dd2 {
    IDirectDraw2Vtbl* lpVtbl;
    IDirectDraw2* real;
} tWindowed_dd2;

typedef struct tWindowed_primary {
    IDirectDrawSurfaceVtbl* lpVtbl;
    LONG ref_count;
    IDirectDrawSurface* back;
    int width;
    int height;
} tWindowed_primary;

#define DD_REAL(THIS) (((tWindowed_dd*)(THIS))->real)
#define DD2_REAL(THIS) (((tWindowed_dd2*)(THIS))->real)
#define PRIMARY(THIS) ((tWindowed_primary*)(THIS))
#define PRIMARY_BACK(THIS) (((tWindowed_primary*)(THIS))->back)

#define PRIMARY_CAPS (DDSCAPS_PRIMARYSURFACE | DDSCAPS_FRONTBUFFER | DDSCAPS_FLIP | DDSCAPS_COMPLEX | DDSCAPS_VISIBLE | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY)

static IDirectDraw2* WrapDirectDraw2(IDirectDraw2* pReal);

/* Present */

static void PresentBackBuffer(tWindowed_primary* pPrimary) {
    HWND hwnd;
    HDC src_dc;
    HDC dst_dc;
    RECT rect;
    HRESULT hr;

    hwnd = (HWND)gHWnd;
    if (hwnd == NULL || IsIconic(hwnd)) {
        return;
    }
    if (!GetClientRect(hwnd, &rect) || rect.right <= 0 || rect.bottom <= 0) {
        return;
    }
    hr = IDirectDrawSurface_GetDC(pPrimary->back, &src_dc);
    if (hr == DDERR_SURFACELOST) {
        IDirectDrawSurface_Restore(pPrimary->back);
        return;
    }
    if (FAILED(hr)) {
        return;
    }
    dst_dc = GetDC(hwnd);
    if (dst_dc != NULL) {
        if (rect.right == pPrimary->width && rect.bottom == pPrimary->height) {
            BitBlt(dst_dc, 0, 0, pPrimary->width, pPrimary->height, src_dc, 0, 0, SRCCOPY);
        } else {
            SetStretchBltMode(dst_dc, COLORONCOLOR);
            StretchBlt(dst_dc, 0, 0, rect.right, rect.bottom, src_dc, 0, 0, pPrimary->width, pPrimary->height, SRCCOPY);
        }
        ReleaseDC(hwnd, dst_dc);
    }
    IDirectDrawSurface_ReleaseDC(pPrimary->back, src_dc);
    if (gDwmFlush != NULL) {
        gDwmFlush();
    }
}

/* Fake primary surface: aliases the off-screen back buffer, Flip copies it to the window */

static HRESULT WINAPI Primary_QueryInterface(IDirectDrawSurface* This, REFIID riid, void** ppvObject) {
    if (IsEqualGUID(riid, &IID_IUnknown) || IsEqualGUID(riid, &IID_IDirectDrawSurface)) {
        PRIMARY(This)->ref_count += 1;
        *ppvObject = This;
        return DD_OK;
    }
    *ppvObject = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI Primary_AddRef(IDirectDrawSurface* This) {
    PRIMARY(This)->ref_count += 1;
    return PRIMARY(This)->ref_count;
}

static ULONG WINAPI Primary_Release(IDirectDrawSurface* This) {
    tWindowed_primary* primary;

    primary = PRIMARY(This);
    primary->ref_count -= 1;
    if (primary->ref_count > 0) {
        return primary->ref_count;
    }
    PDWindowedReleaseMouse();
    IDirectDrawSurface_Release(primary->back);
    free(primary);
    return 0;
}

static HRESULT WINAPI Primary_AddAttachedSurface(IDirectDrawSurface* This, LPDIRECTDRAWSURFACE lpDDSAttachedSurface) {
    return IDirectDrawSurface_AddAttachedSurface(PRIMARY_BACK(This), lpDDSAttachedSurface);
}

static HRESULT WINAPI Primary_AddOverlayDirtyRect(IDirectDrawSurface* This, LPRECT lpRect) {
    return DDERR_UNSUPPORTED;
}

static HRESULT WINAPI Primary_Blt(IDirectDrawSurface* This, LPRECT lpDestRect, LPDIRECTDRAWSURFACE lpDDSrcSurface, LPRECT lpSrcRect, DWORD dwFlags, LPDDBLTFX lpDDBltFx) {
    return IDirectDrawSurface_Blt(PRIMARY_BACK(This), lpDestRect, lpDDSrcSurface, lpSrcRect, dwFlags, lpDDBltFx);
}

static HRESULT WINAPI Primary_BltBatch(IDirectDrawSurface* This, LPDDBLTBATCH lpDDBltBatch, DWORD dwCount, DWORD dwFlags) {
    return DDERR_UNSUPPORTED;
}

static HRESULT WINAPI Primary_BltFast(IDirectDrawSurface* This, DWORD dwX, DWORD dwY, LPDIRECTDRAWSURFACE lpDDSrcSurface, LPRECT lpSrcRect, DWORD dwTrans) {
    return IDirectDrawSurface_BltFast(PRIMARY_BACK(This), dwX, dwY, lpDDSrcSurface, lpSrcRect, dwTrans);
}

static HRESULT WINAPI Primary_DeleteAttachedSurface(IDirectDrawSurface* This, DWORD dwFlags, LPDIRECTDRAWSURFACE lpDDSAttachedSurface) {
    return IDirectDrawSurface_DeleteAttachedSurface(PRIMARY_BACK(This), dwFlags, lpDDSAttachedSurface);
}

static HRESULT WINAPI Primary_EnumAttachedSurfaces(IDirectDrawSurface* This, LPVOID lpContext, LPDDENUMSURFACESCALLBACK lpEnumSurfacesCallback) {
    return DDERR_UNSUPPORTED;
}

static HRESULT WINAPI Primary_EnumOverlayZOrders(IDirectDrawSurface* This, DWORD dwFlags, LPVOID lpContext, LPDDENUMSURFACESCALLBACK lpfnCallback) {
    return DDERR_UNSUPPORTED;
}

static HRESULT WINAPI Primary_Flip(IDirectDrawSurface* This, LPDIRECTDRAWSURFACE lpDDSurfaceTargetOverride, DWORD dwFlags) {
    PresentBackBuffer(PRIMARY(This));
    return DD_OK;
}

static HRESULT WINAPI Primary_GetAttachedSurface(IDirectDrawSurface* This, LPDDSCAPS lpDDSCaps, LPDIRECTDRAWSURFACE* lplpDDAttachedSurface) {
    if (lpDDSCaps != NULL && (lpDDSCaps->dwCaps & DDSCAPS_BACKBUFFER)) {
        IDirectDrawSurface_AddRef(PRIMARY_BACK(This));
        *lplpDDAttachedSurface = PRIMARY_BACK(This);
        return DD_OK;
    }
    return IDirectDrawSurface_GetAttachedSurface(PRIMARY_BACK(This), lpDDSCaps, lplpDDAttachedSurface);
}

static HRESULT WINAPI Primary_GetBltStatus(IDirectDrawSurface* This, DWORD dwFlags) {
    return IDirectDrawSurface_GetBltStatus(PRIMARY_BACK(This), dwFlags);
}

static HRESULT WINAPI Primary_GetCaps(IDirectDrawSurface* This, LPDDSCAPS lpDDSCaps) {
    lpDDSCaps->dwCaps = PRIMARY_CAPS;
    return DD_OK;
}

static HRESULT WINAPI Primary_GetClipper(IDirectDrawSurface* This, LPDIRECTDRAWCLIPPER* lplpDDClipper) {
    return DDERR_NOCLIPPERATTACHED;
}

static HRESULT WINAPI Primary_GetColorKey(IDirectDrawSurface* This, DWORD dwFlags, LPDDCOLORKEY lpDDColorKey) {
    return IDirectDrawSurface_GetColorKey(PRIMARY_BACK(This), dwFlags, lpDDColorKey);
}

static HRESULT WINAPI Primary_GetDC(IDirectDrawSurface* This, HDC* lphDC) {
    return IDirectDrawSurface_GetDC(PRIMARY_BACK(This), lphDC);
}

static HRESULT WINAPI Primary_GetFlipStatus(IDirectDrawSurface* This, DWORD dwFlags) {
    return DD_OK;
}

static HRESULT WINAPI Primary_GetOverlayPosition(IDirectDrawSurface* This, LPLONG lplX, LPLONG lplY) {
    return DDERR_NOTAOVERLAYSURFACE;
}

static HRESULT WINAPI Primary_GetPalette(IDirectDrawSurface* This, LPDIRECTDRAWPALETTE* lplpDDPalette) {
    return IDirectDrawSurface_GetPalette(PRIMARY_BACK(This), lplpDDPalette);
}

static HRESULT WINAPI Primary_GetPixelFormat(IDirectDrawSurface* This, LPDDPIXELFORMAT lpDDPixelFormat) {
    return IDirectDrawSurface_GetPixelFormat(PRIMARY_BACK(This), lpDDPixelFormat);
}

static HRESULT WINAPI Primary_GetSurfaceDesc(IDirectDrawSurface* This, LPDDSURFACEDESC lpDDSurfaceDesc) {
    HRESULT hr;

    hr = IDirectDrawSurface_GetSurfaceDesc(PRIMARY_BACK(This), lpDDSurfaceDesc);
    if (SUCCEEDED(hr)) {
        lpDDSurfaceDesc->ddsCaps.dwCaps = PRIMARY_CAPS;
    }
    return hr;
}

static HRESULT WINAPI Primary_Initialize(IDirectDrawSurface* This, LPDIRECTDRAW lpDD, LPDDSURFACEDESC lpDDSurfaceDesc) {
    return DDERR_ALREADYINITIALIZED;
}

static HRESULT WINAPI Primary_IsLost(IDirectDrawSurface* This) {
    return IDirectDrawSurface_IsLost(PRIMARY_BACK(This));
}

static HRESULT WINAPI Primary_Lock(IDirectDrawSurface* This, LPRECT lpDestRect, LPDDSURFACEDESC lpDDSurfaceDesc, DWORD dwFlags, HANDLE hEvent) {
    return IDirectDrawSurface_Lock(PRIMARY_BACK(This), lpDestRect, lpDDSurfaceDesc, dwFlags, hEvent);
}

static HRESULT WINAPI Primary_ReleaseDC(IDirectDrawSurface* This, HDC hDC) {
    return IDirectDrawSurface_ReleaseDC(PRIMARY_BACK(This), hDC);
}

static HRESULT WINAPI Primary_Restore(IDirectDrawSurface* This) {
    return IDirectDrawSurface_Restore(PRIMARY_BACK(This));
}

static HRESULT WINAPI Primary_SetClipper(IDirectDrawSurface* This, LPDIRECTDRAWCLIPPER lpDDClipper) {
    return DD_OK;
}

static HRESULT WINAPI Primary_SetColorKey(IDirectDrawSurface* This, DWORD dwFlags, LPDDCOLORKEY lpDDColorKey) {
    return IDirectDrawSurface_SetColorKey(PRIMARY_BACK(This), dwFlags, lpDDColorKey);
}

static HRESULT WINAPI Primary_SetOverlayPosition(IDirectDrawSurface* This, LONG lX, LONG lY) {
    return DDERR_NOTAOVERLAYSURFACE;
}

static HRESULT WINAPI Primary_SetPalette(IDirectDrawSurface* This, LPDIRECTDRAWPALETTE lpDDPalette) {
    return IDirectDrawSurface_SetPalette(PRIMARY_BACK(This), lpDDPalette);
}

static HRESULT WINAPI Primary_Unlock(IDirectDrawSurface* This, LPVOID lpSurfaceData) {
    return IDirectDrawSurface_Unlock(PRIMARY_BACK(This), lpSurfaceData);
}

static HRESULT WINAPI Primary_UpdateOverlay(IDirectDrawSurface* This, LPRECT lpSrcRect, LPDIRECTDRAWSURFACE lpDDDestSurface, LPRECT lpDestRect, DWORD dwFlags, LPDDOVERLAYFX lpDDOverlayFx) {
    return DDERR_NOTAOVERLAYSURFACE;
}

static HRESULT WINAPI Primary_UpdateOverlayDisplay(IDirectDrawSurface* This, DWORD dwFlags) {
    return DDERR_NOTAOVERLAYSURFACE;
}

static HRESULT WINAPI Primary_UpdateOverlayZOrder(IDirectDrawSurface* This, DWORD dwFlags, LPDIRECTDRAWSURFACE lpDDSReference) {
    return DDERR_NOTAOVERLAYSURFACE;
}

static IDirectDrawSurfaceVtbl gWindowed_primary_vtbl = {
    Primary_QueryInterface,
    Primary_AddRef,
    Primary_Release,
    Primary_AddAttachedSurface,
    Primary_AddOverlayDirtyRect,
    Primary_Blt,
    Primary_BltBatch,
    Primary_BltFast,
    Primary_DeleteAttachedSurface,
    Primary_EnumAttachedSurfaces,
    Primary_EnumOverlayZOrders,
    Primary_Flip,
    Primary_GetAttachedSurface,
    Primary_GetBltStatus,
    Primary_GetCaps,
    Primary_GetClipper,
    Primary_GetColorKey,
    Primary_GetDC,
    Primary_GetFlipStatus,
    Primary_GetOverlayPosition,
    Primary_GetPalette,
    Primary_GetPixelFormat,
    Primary_GetSurfaceDesc,
    Primary_Initialize,
    Primary_IsLost,
    Primary_Lock,
    Primary_ReleaseDC,
    Primary_Restore,
    Primary_SetClipper,
    Primary_SetColorKey,
    Primary_SetOverlayPosition,
    Primary_SetPalette,
    Primary_Unlock,
    Primary_UpdateOverlay,
    Primary_UpdateOverlayDisplay,
    Primary_UpdateOverlayZOrder,
};

static int IsPrimarySurfaceRequest(const DDSURFACEDESC* pDesc) {
    return pDesc != NULL && (pDesc->dwFlags & DDSD_CAPS) && (pDesc->ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE);
}

/* Exactly one of pDD and pDD2 is non-NULL */
static HRESULT CreateWindowedPrimary(IDirectDraw* pDD, IDirectDraw2* pDD2, LPDIRECTDRAWSURFACE* pSurface) {
    static const DWORD back_caps[] = {
        DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY,
        DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE,
    };
    DDSURFACEDESC desc;
    LPDIRECTDRAWSURFACE back;
    tWindowed_primary* primary;
    HRESULT hr;
    int i;

    hr = DDERR_GENERIC;
    back = NULL;
    for (i = 0; i < (int)(sizeof(back_caps) / sizeof(back_caps[0])); i++) {
        memset(&desc, 0, sizeof(desc));
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
        desc.dwWidth = WINDOWED_GAME_WIDTH;
        desc.dwHeight = WINDOWED_GAME_HEIGHT;
        desc.ddsCaps.dwCaps = back_caps[i];
        desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 16;
        desc.ddpfPixelFormat.dwRBitMask = 0xf800;
        desc.ddpfPixelFormat.dwGBitMask = 0x07e0;
        desc.ddpfPixelFormat.dwBBitMask = 0x001f;
        if (pDD != NULL) {
            hr = IDirectDraw_CreateSurface(pDD, &desc, &back, NULL);
        } else {
            hr = IDirectDraw2_CreateSurface(pDD2, &desc, &back, NULL);
        }
        dr_dprintf("Windowed mode: create %dx%d RGB565 back buffer (caps 0x%lx) -> 0x%08lx",
            WINDOWED_GAME_WIDTH, WINDOWED_GAME_HEIGHT, back_caps[i], (unsigned long)hr);
        if (SUCCEEDED(hr)) {
            break;
        }
    }
    if (FAILED(hr)) {
        return hr;
    }
    primary = calloc(1, sizeof(*primary));
    if (primary == NULL) {
        IDirectDrawSurface_Release(back);
        return DDERR_OUTOFMEMORY;
    }
    primary->lpVtbl = &gWindowed_primary_vtbl;
    primary->ref_count = 1;
    primary->back = back;
    primary->width = WINDOWED_GAME_WIDTH;
    primary->height = WINDOWED_GAME_HEIGHT;
    *pSurface = (LPDIRECTDRAWSURFACE)primary;
    return DD_OK;
}

static HRESULT EnumWindowedDisplayMode(LPVOID lpContext, LPDDENUMMODESCALLBACK lpEnumModesCallback) {
    DDSURFACEDESC desc;

    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_PIXELFORMAT;
    desc.dwWidth = WINDOWED_GAME_WIDTH;
    desc.dwHeight = WINDOWED_GAME_HEIGHT;
    desc.lPitch = WINDOWED_GAME_WIDTH * 2;
    desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
    desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
    desc.ddpfPixelFormat.dwRGBBitCount = 16;
    desc.ddpfPixelFormat.dwRBitMask = 0xf800;
    desc.ddpfPixelFormat.dwGBitMask = 0x07e0;
    desc.ddpfPixelFormat.dwBBitMask = 0x001f;
    lpEnumModesCallback(&desc, lpContext);
    return DD_OK;
}

/* IDirectDraw wrapper */

static HRESULT WINAPI DD_QueryInterface(IDirectDraw* This, REFIID riid, void** ppvObject) {
    IDirectDraw2* real2;
    HRESULT hr;

    if (IsEqualGUID(riid, &IID_IDirectDraw2)) {
        hr = IDirectDraw_QueryInterface(DD_REAL(This), riid, (void**)&real2);
        if (SUCCEEDED(hr)) {
            *ppvObject = WrapDirectDraw2(real2);
            if (*ppvObject == NULL) {
                IDirectDraw2_Release(real2);
                hr = E_OUTOFMEMORY;
            }
        }
        return hr;
    }
    if (IsEqualGUID(riid, &IID_IUnknown) || IsEqualGUID(riid, &IID_IDirectDraw)) {
        IDirectDraw_AddRef(DD_REAL(This));
        *ppvObject = This;
        return DD_OK;
    }
    return IDirectDraw_QueryInterface(DD_REAL(This), riid, ppvObject);
}

static ULONG WINAPI DD_AddRef(IDirectDraw* This) {
    return IDirectDraw_AddRef(DD_REAL(This));
}

static ULONG WINAPI DD_Release(IDirectDraw* This) {
    ULONG count;

    count = IDirectDraw_Release(DD_REAL(This));
    if (count == 0) {
        free(This);
    }
    return count;
}

static HRESULT WINAPI DD_Compact(IDirectDraw* This) {
    return IDirectDraw_Compact(DD_REAL(This));
}

static HRESULT WINAPI DD_CreateClipper(IDirectDraw* This, DWORD dwFlags, LPDIRECTDRAWCLIPPER* lplpDDClipper, IUnknown* pUnkOuter) {
    return IDirectDraw_CreateClipper(DD_REAL(This), dwFlags, lplpDDClipper, pUnkOuter);
}

static HRESULT WINAPI DD_CreatePalette(IDirectDraw* This, DWORD dwFlags, LPPALETTEENTRY lpColorTable, LPDIRECTDRAWPALETTE* lplpDDPalette, IUnknown* pUnkOuter) {
    return IDirectDraw_CreatePalette(DD_REAL(This), dwFlags, lpColorTable, lplpDDPalette, pUnkOuter);
}

static HRESULT WINAPI DD_CreateSurface(IDirectDraw* This, LPDDSURFACEDESC lpDDSurfaceDesc, LPDIRECTDRAWSURFACE* lplpDDSurface, IUnknown* pUnkOuter) {
    if (IsPrimarySurfaceRequest(lpDDSurfaceDesc)) {
        return CreateWindowedPrimary(DD_REAL(This), NULL, lplpDDSurface);
    }
    return IDirectDraw_CreateSurface(DD_REAL(This), lpDDSurfaceDesc, lplpDDSurface, pUnkOuter);
}

static HRESULT WINAPI DD_DuplicateSurface(IDirectDraw* This, LPDIRECTDRAWSURFACE lpDDSurface, LPDIRECTDRAWSURFACE* lplpDupDDSurface) {
    return IDirectDraw_DuplicateSurface(DD_REAL(This), lpDDSurface, lplpDupDDSurface);
}

static HRESULT WINAPI DD_EnumDisplayModes(IDirectDraw* This, DWORD dwFlags, LPDDSURFACEDESC lpDDSurfaceDesc, LPVOID lpContext, LPDDENUMMODESCALLBACK lpEnumModesCallback) {
    return EnumWindowedDisplayMode(lpContext, lpEnumModesCallback);
}

static HRESULT WINAPI DD_EnumSurfaces(IDirectDraw* This, DWORD dwFlags, LPDDSURFACEDESC lpDDSD, LPVOID lpContext, LPDDENUMSURFACESCALLBACK lpEnumSurfacesCallback) {
    return IDirectDraw_EnumSurfaces(DD_REAL(This), dwFlags, lpDDSD, lpContext, lpEnumSurfacesCallback);
}

static HRESULT WINAPI DD_FlipToGDISurface(IDirectDraw* This) {
    return DD_OK;
}

static HRESULT WINAPI DD_GetCaps(IDirectDraw* This, LPDDCAPS lpDDDriverCaps, LPDDCAPS lpDDHELCaps) {
    return IDirectDraw_GetCaps(DD_REAL(This), lpDDDriverCaps, lpDDHELCaps);
}

static HRESULT WINAPI DD_GetDisplayMode(IDirectDraw* This, LPDDSURFACEDESC lpDDSurfaceDesc) {
    return IDirectDraw_GetDisplayMode(DD_REAL(This), lpDDSurfaceDesc);
}

static HRESULT WINAPI DD_GetFourCCCodes(IDirectDraw* This, LPDWORD lpNumCodes, LPDWORD lpCodes) {
    return IDirectDraw_GetFourCCCodes(DD_REAL(This), lpNumCodes, lpCodes);
}

static HRESULT WINAPI DD_GetGDISurface(IDirectDraw* This, LPDIRECTDRAWSURFACE* lplpGDIDDSurface) {
    return IDirectDraw_GetGDISurface(DD_REAL(This), lplpGDIDDSurface);
}

static HRESULT WINAPI DD_GetMonitorFrequency(IDirectDraw* This, LPDWORD lpdwFrequency) {
    return IDirectDraw_GetMonitorFrequency(DD_REAL(This), lpdwFrequency);
}

static HRESULT WINAPI DD_GetScanLine(IDirectDraw* This, LPDWORD lpdwScanLine) {
    return IDirectDraw_GetScanLine(DD_REAL(This), lpdwScanLine);
}

static HRESULT WINAPI DD_GetVerticalBlankStatus(IDirectDraw* This, WINBOOL* lpbIsInVB) {
    return IDirectDraw_GetVerticalBlankStatus(DD_REAL(This), lpbIsInVB);
}

static HRESULT WINAPI DD_Initialize(IDirectDraw* This, GUID* lpGUID) {
    return IDirectDraw_Initialize(DD_REAL(This), lpGUID);
}

static HRESULT WINAPI DD_RestoreDisplayMode(IDirectDraw* This) {
    return DD_OK;
}

static HRESULT WINAPI DD_SetCooperativeLevel(IDirectDraw* This, HWND hWnd, DWORD dwFlags) {
    dr_dprintf("Windowed mode: SetCooperativeLevel(0x%lx) -> DDSCL_NORMAL", dwFlags);
    return IDirectDraw_SetCooperativeLevel(DD_REAL(This), hWnd, DDSCL_NORMAL);
}

static HRESULT WINAPI DD_SetDisplayMode(IDirectDraw* This, DWORD dwWidth, DWORD dwHeight, DWORD dwBPP) {
    dr_dprintf("Windowed mode: ignoring SetDisplayMode(%lu, %lu, %lu)", dwWidth, dwHeight, dwBPP);
    return DD_OK;
}

static HRESULT WINAPI DD_WaitForVerticalBlank(IDirectDraw* This, DWORD dwFlags, HANDLE hEvent) {
    return IDirectDraw_WaitForVerticalBlank(DD_REAL(This), dwFlags, hEvent);
}

static IDirectDrawVtbl gWindowed_dd_vtbl = {
    DD_QueryInterface,
    DD_AddRef,
    DD_Release,
    DD_Compact,
    DD_CreateClipper,
    DD_CreatePalette,
    DD_CreateSurface,
    DD_DuplicateSurface,
    DD_EnumDisplayModes,
    DD_EnumSurfaces,
    DD_FlipToGDISurface,
    DD_GetCaps,
    DD_GetDisplayMode,
    DD_GetFourCCCodes,
    DD_GetGDISurface,
    DD_GetMonitorFrequency,
    DD_GetScanLine,
    DD_GetVerticalBlankStatus,
    DD_Initialize,
    DD_RestoreDisplayMode,
    DD_SetCooperativeLevel,
    DD_SetDisplayMode,
    DD_WaitForVerticalBlank,
};

static IDirectDraw* WrapDirectDraw(IDirectDraw* pReal) {
    tWindowed_dd* wrapper;

    wrapper = calloc(1, sizeof(*wrapper));
    if (wrapper == NULL) {
        return NULL;
    }
    wrapper->lpVtbl = &gWindowed_dd_vtbl;
    wrapper->real = pReal;
    return (IDirectDraw*)wrapper;
}

/* IDirectDraw2 wrapper */

static HRESULT WINAPI DD2_QueryInterface(IDirectDraw2* This, REFIID riid, void** ppvObject) {
    IDirectDraw* real;
    HRESULT hr;

    if (IsEqualGUID(riid, &IID_IUnknown) || IsEqualGUID(riid, &IID_IDirectDraw2)) {
        IDirectDraw2_AddRef(DD2_REAL(This));
        *ppvObject = This;
        return DD_OK;
    }
    if (IsEqualGUID(riid, &IID_IDirectDraw)) {
        hr = IDirectDraw2_QueryInterface(DD2_REAL(This), riid, (void**)&real);
        if (SUCCEEDED(hr)) {
            *ppvObject = WrapDirectDraw(real);
            if (*ppvObject == NULL) {
                IDirectDraw_Release(real);
                hr = E_OUTOFMEMORY;
            }
        }
        return hr;
    }
    return IDirectDraw2_QueryInterface(DD2_REAL(This), riid, ppvObject);
}

static ULONG WINAPI DD2_AddRef(IDirectDraw2* This) {
    return IDirectDraw2_AddRef(DD2_REAL(This));
}

static ULONG WINAPI DD2_Release(IDirectDraw2* This) {
    ULONG count;

    count = IDirectDraw2_Release(DD2_REAL(This));
    if (count == 0) {
        free(This);
    }
    return count;
}

static HRESULT WINAPI DD2_Compact(IDirectDraw2* This) {
    return IDirectDraw2_Compact(DD2_REAL(This));
}

static HRESULT WINAPI DD2_CreateClipper(IDirectDraw2* This, DWORD dwFlags, LPDIRECTDRAWCLIPPER* lplpDDClipper, IUnknown* pUnkOuter) {
    return IDirectDraw2_CreateClipper(DD2_REAL(This), dwFlags, lplpDDClipper, pUnkOuter);
}

static HRESULT WINAPI DD2_CreatePalette(IDirectDraw2* This, DWORD dwFlags, LPPALETTEENTRY lpColorTable, LPDIRECTDRAWPALETTE* lplpDDPalette, IUnknown* pUnkOuter) {
    return IDirectDraw2_CreatePalette(DD2_REAL(This), dwFlags, lpColorTable, lplpDDPalette, pUnkOuter);
}

static HRESULT WINAPI DD2_CreateSurface(IDirectDraw2* This, LPDDSURFACEDESC lpDDSurfaceDesc, LPDIRECTDRAWSURFACE* lplpDDSurface, IUnknown* pUnkOuter) {
    if (IsPrimarySurfaceRequest(lpDDSurfaceDesc)) {
        return CreateWindowedPrimary(NULL, DD2_REAL(This), lplpDDSurface);
    }
    return IDirectDraw2_CreateSurface(DD2_REAL(This), lpDDSurfaceDesc, lplpDDSurface, pUnkOuter);
}

static HRESULT WINAPI DD2_DuplicateSurface(IDirectDraw2* This, LPDIRECTDRAWSURFACE lpDDSurface, LPDIRECTDRAWSURFACE* lplpDupDDSurface) {
    return IDirectDraw2_DuplicateSurface(DD2_REAL(This), lpDDSurface, lplpDupDDSurface);
}

static HRESULT WINAPI DD2_EnumDisplayModes(IDirectDraw2* This, DWORD dwFlags, LPDDSURFACEDESC lpDDSurfaceDesc, LPVOID lpContext, LPDDENUMMODESCALLBACK lpEnumModesCallback) {
    return EnumWindowedDisplayMode(lpContext, lpEnumModesCallback);
}

static HRESULT WINAPI DD2_EnumSurfaces(IDirectDraw2* This, DWORD dwFlags, LPDDSURFACEDESC lpDDSD, LPVOID lpContext, LPDDENUMSURFACESCALLBACK lpEnumSurfacesCallback) {
    return IDirectDraw2_EnumSurfaces(DD2_REAL(This), dwFlags, lpDDSD, lpContext, lpEnumSurfacesCallback);
}

static HRESULT WINAPI DD2_FlipToGDISurface(IDirectDraw2* This) {
    return DD_OK;
}

static HRESULT WINAPI DD2_GetCaps(IDirectDraw2* This, LPDDCAPS lpDDDriverCaps, LPDDCAPS lpDDHELCaps) {
    return IDirectDraw2_GetCaps(DD2_REAL(This), lpDDDriverCaps, lpDDHELCaps);
}

static HRESULT WINAPI DD2_GetDisplayMode(IDirectDraw2* This, LPDDSURFACEDESC lpDDSurfaceDesc) {
    return IDirectDraw2_GetDisplayMode(DD2_REAL(This), lpDDSurfaceDesc);
}

static HRESULT WINAPI DD2_GetFourCCCodes(IDirectDraw2* This, LPDWORD lpNumCodes, LPDWORD lpCodes) {
    return IDirectDraw2_GetFourCCCodes(DD2_REAL(This), lpNumCodes, lpCodes);
}

static HRESULT WINAPI DD2_GetGDISurface(IDirectDraw2* This, LPDIRECTDRAWSURFACE* lplpGDIDDSurface) {
    return IDirectDraw2_GetGDISurface(DD2_REAL(This), lplpGDIDDSurface);
}

static HRESULT WINAPI DD2_GetMonitorFrequency(IDirectDraw2* This, LPDWORD lpdwFrequency) {
    return IDirectDraw2_GetMonitorFrequency(DD2_REAL(This), lpdwFrequency);
}

static HRESULT WINAPI DD2_GetScanLine(IDirectDraw2* This, LPDWORD lpdwScanLine) {
    return IDirectDraw2_GetScanLine(DD2_REAL(This), lpdwScanLine);
}

static HRESULT WINAPI DD2_GetVerticalBlankStatus(IDirectDraw2* This, WINBOOL* lpbIsInVB) {
    return IDirectDraw2_GetVerticalBlankStatus(DD2_REAL(This), lpbIsInVB);
}

static HRESULT WINAPI DD2_Initialize(IDirectDraw2* This, GUID* lpGUID) {
    return IDirectDraw2_Initialize(DD2_REAL(This), lpGUID);
}

static HRESULT WINAPI DD2_RestoreDisplayMode(IDirectDraw2* This) {
    return DD_OK;
}

static HRESULT WINAPI DD2_SetCooperativeLevel(IDirectDraw2* This, HWND hWnd, DWORD dwFlags) {
    dr_dprintf("Windowed mode: SetCooperativeLevel(0x%lx) -> DDSCL_NORMAL", dwFlags);
    return IDirectDraw2_SetCooperativeLevel(DD2_REAL(This), hWnd, DDSCL_NORMAL);
}

static HRESULT WINAPI DD2_SetDisplayMode(IDirectDraw2* This, DWORD dwWidth, DWORD dwHeight, DWORD dwBPP, DWORD dwRefreshRate, DWORD dwFlags) {
    dr_dprintf("Windowed mode: ignoring SetDisplayMode(%lu, %lu, %lu)", dwWidth, dwHeight, dwBPP);
    return DD_OK;
}

static HRESULT WINAPI DD2_WaitForVerticalBlank(IDirectDraw2* This, DWORD dwFlags, HANDLE hEvent) {
    return IDirectDraw2_WaitForVerticalBlank(DD2_REAL(This), dwFlags, hEvent);
}

static HRESULT WINAPI DD2_GetAvailableVidMem(IDirectDraw2* This, LPDDSCAPS lpDDCaps, LPDWORD lpdwTotal, LPDWORD lpdwFree) {
    return IDirectDraw2_GetAvailableVidMem(DD2_REAL(This), lpDDCaps, lpdwTotal, lpdwFree);
}

static IDirectDraw2Vtbl gWindowed_dd2_vtbl = {
    DD2_QueryInterface,
    DD2_AddRef,
    DD2_Release,
    DD2_Compact,
    DD2_CreateClipper,
    DD2_CreatePalette,
    DD2_CreateSurface,
    DD2_DuplicateSurface,
    DD2_EnumDisplayModes,
    DD2_EnumSurfaces,
    DD2_FlipToGDISurface,
    DD2_GetCaps,
    DD2_GetDisplayMode,
    DD2_GetFourCCCodes,
    DD2_GetGDISurface,
    DD2_GetMonitorFrequency,
    DD2_GetScanLine,
    DD2_GetVerticalBlankStatus,
    DD2_Initialize,
    DD2_RestoreDisplayMode,
    DD2_SetCooperativeLevel,
    DD2_SetDisplayMode,
    DD2_WaitForVerticalBlank,
    DD2_GetAvailableVidMem,
};

static IDirectDraw2* WrapDirectDraw2(IDirectDraw2* pReal) {
    tWindowed_dd2* wrapper;

    wrapper = calloc(1, sizeof(*wrapper));
    if (wrapper == NULL) {
        return NULL;
    }
    wrapper->lpVtbl = &gWindowed_dd2_vtbl;
    wrapper->real = pReal;
    return (IDirectDraw2*)wrapper;
}

/* Hooked imports of the renderer driver */

static HRESULT WINAPI Hook_DirectDrawCreate(GUID* lpGUID, LPDIRECTDRAW* lplpDD, IUnknown* pUnkOuter) {
    IDirectDraw* wrapper;
    HRESULT hr;

    hr = gReal_DirectDrawCreate(lpGUID, lplpDD, pUnkOuter);
    if (SUCCEEDED(hr) && lplpDD != NULL && *lplpDD != NULL) {
        wrapper = WrapDirectDraw(*lplpDD);
        if (wrapper == NULL) {
            IDirectDraw_Release(*lplpDD);
            *lplpDD = NULL;
            return DDERR_OUTOFMEMORY;
        }
        *lplpDD = wrapper;
    }
    return hr;
}

static FARPROC WINAPI Hook_GetProcAddress(HMODULE hModule, LPCSTR lpProcName) {
    FARPROC proc;

    proc = gReal_GetProcAddress(hModule, lpProcName);
    if (proc != NULL && ((ULONG_PTR)lpProcName >> 16) != 0 && strcmp(lpProcName, "DirectDrawCreate") == 0) {
        dr_dprintf("Windowed mode: wrapping DirectDrawCreate");
        gReal_DirectDrawCreate = (tDirectDrawCreate_fn*)(void*)proc;
        return (FARPROC)(void*)Hook_DirectDrawCreate;
    }
    return proc;
}

static BOOL WINAPI Hook_MoveWindow(HWND hWnd, int X, int Y, int nWidth, int nHeight, BOOL bRepaint) {
    if (hWnd == (HWND)gHWnd) {
        dr_dprintf("Windowed mode: ignoring MoveWindow(%d, %d, %d, %d) of the game window", X, Y, nWidth, nHeight);
        return TRUE;
    }
    return gReal_MoveWindow(hWnd, X, Y, nWidth, nHeight, bRepaint);
}

static int PatchImageImport(br_image* pImage, void* pReal, void* pHook) {
    br_image_section* section;
    void** entry;
    void** end;
    br_size_t size;
    DWORD old_protect;
    int i;
    int count;

    count = 0;
    for (i = 0; i < pImage->n_sections; i++) {
        section = &pImage->sections[i];
        if (section->base == NULL || section->name == NULL || strcmp(section->name, ".idata") != 0) {
            continue;
        }
        size = section->mem_size < section->data_size ? section->mem_size : section->data_size;
        entry = (void**)section->base;
        end = (void**)((char*)section->base + (size & ~(br_size_t)(sizeof(void*) - 1)));
        for (; entry < end; entry++) {
            if (*entry != pReal) {
                continue;
            }
            if (!VirtualProtect(entry, sizeof(*entry), PAGE_READWRITE, &old_protect)) {
                continue;
            }
            *entry = pHook;
            VirtualProtect(entry, sizeof(*entry), old_protect, &old_protect);
            count++;
        }
    }
    return count;
}

/* Public interface */

int PDWindowedParseArgument(const char* pArgument) {
    const char* p;
    int width;
    int height;

    if (strncmp(pArgument, "-WINDOW", 7) != 0) {
        return 0;
    }
    p = pArgument + 7;
    if (*p == '\0') {
        gPD_windowed = 1;
        return 1;
    }
    if (*p != '=') {
        return 0;
    }
    width = atoi(p + 1);
    p = strpbrk(p + 1, "xX");
    height = p != NULL ? atoi(p + 1) : 0;
    if (width < 320 || height < 240) {
        dr_dprintf("Windowed mode: bad window size \"%s\", using %dx%d", pArgument, WINDOWED_GAME_WIDTH, WINDOWED_GAME_HEIGHT);
        width = WINDOWED_GAME_WIDTH;
        height = WINDOWED_GAME_HEIGHT;
    }
    gWindowed_client_width = width;
    gWindowed_client_height = height;
    gPD_windowed = 1;
    return 1;
}

HWND PDWindowedCreateWindow(HINSTANCE pInstance, const char* pClass_name, const char* pTitle) {
    DWORD style;
    RECT rect;
    RECT work_area;
    int width;
    int height;
    int x;
    int y;

    style = WS_OVERLAPPEDWINDOW;
    rect.left = 0;
    rect.top = 0;
    rect.right = gWindowed_client_width;
    rect.bottom = gWindowed_client_height;
    AdjustWindowRectEx(&rect, style, FALSE, 0);
    width = rect.right - rect.left;
    height = rect.bottom - rect.top;
    if (!SystemParametersInfoA(SPI_GETWORKAREA, 0, &work_area, 0)) {
        work_area.left = 0;
        work_area.top = 0;
        work_area.right = GetSystemMetrics(SM_CXSCREEN);
        work_area.bottom = GetSystemMetrics(SM_CYSCREEN);
    }
    x = work_area.left + (work_area.right - work_area.left - width) / 2;
    y = work_area.top + (work_area.bottom - work_area.top - height) / 2;
    if (x < work_area.left) {
        x = work_area.left;
    }
    if (y < work_area.top) {
        y = work_area.top;
    }
    dr_dprintf("Windowed mode: %dx%d client area", gWindowed_client_width, gWindowed_client_height);
    return CreateWindowExA(0, pClass_name, pTitle, style | WS_VISIBLE, x, y, width, height, NULL, NULL, pInstance, NULL);
}

void PDWindowedHookRenderer(const char* pRenderer) {
    br_image* image;
    HMODULE module;

    if (!gPD_windowed) {
        return;
    }
    if (strcmp(pRenderer, "D3D") != 0) {
        BrFailure("Windowed mode needs the D3D renderer (-D3D)");
    }
    /* Load the driver now (BrDevBeginVar finds it loaded); the extra reference keeps the patched copy alive */
    image = BrImageReference(pRenderer);
    if (image == NULL) {
        BrFailure("Windowed mode: could not load the %s driver", pRenderer);
    }
    module = GetModuleHandleA("KERNEL32.DLL");
    gReal_GetProcAddress = (tGetProcAddress_fn*)(void*)GetProcAddress(module, "GetProcAddress");
    module = GetModuleHandleA("USER32.DLL");
    gReal_MoveWindow = (tMoveWindow_fn*)(void*)GetProcAddress(module, "MoveWindow");
    if (gReal_GetProcAddress == NULL || PatchImageImport(image, (void*)gReal_GetProcAddress, (void*)Hook_GetProcAddress) == 0) {
        BrFailure("Windowed mode: could not hook the %s driver", pRenderer);
    }
    if (gReal_MoveWindow != NULL) {
        PatchImageImport(image, (void*)gReal_MoveWindow, (void*)Hook_MoveWindow);
    }
    module = LoadLibraryA("DWMAPI.DLL");
    if (module != NULL) {
        gDwmFlush = (tDwmFlush_fn*)(void*)GetProcAddress(module, "DwmFlush");
    }
    dr_dprintf("Windowed mode: %s driver hooked", pRenderer);
}

static void ClipMouseToClientArea(HWND pHwnd) {
    RECT rect;
    POINT top_left;
    POINT bottom_right;

    if (!GetClientRect(pHwnd, &rect)) {
        return;
    }
    top_left.x = 0;
    top_left.y = 0;
    bottom_right.x = rect.right;
    bottom_right.y = rect.bottom;
    ClientToScreen(pHwnd, &top_left);
    ClientToScreen(pHwnd, &bottom_right);
    rect.left = top_left.x;
    rect.top = top_left.y;
    rect.right = bottom_right.x;
    rect.bottom = bottom_right.y;
    if (ClipCursor(&rect)) {
        gWindowed_mouse_clipped = 1;
    }
}

void PDWindowedReleaseMouse(void) {
    if (gWindowed_mouse_clipped) {
        ClipCursor(NULL);
        gWindowed_mouse_clipped = 0;
    }
}

int PDWindowedWndProc(HWND pHwnd, UINT pMsg, WPARAM pWParam, LPARAM pLParam, LRESULT* pResult) {
    if (!gPD_windowed) {
        return 0;
    }
    switch (pMsg) {
    case WM_SETCURSOR:
        /* The game draws its own cursor */
        if (LOWORD(pLParam) == HTCLIENT) {
            SetCursor(NULL);
            *pResult = TRUE;
            return 1;
        }
        break;
    case WM_ERASEBKGND:
        *pResult = 1;
        return 1;
    case WM_SYSCOMMAND:
        /* Alt or F10 alone would open the window menu and stall the game loop */
        if (GET_SC_WPARAM(pWParam) == SC_KEYMENU) {
            *pResult = 0;
            return 1;
        }
        break;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        if (GetForegroundWindow() == pHwnd) {
            ClipMouseToClientArea(pHwnd);
        }
        break;
    case WM_ACTIVATEAPP:
        if (!pWParam) {
            PDWindowedReleaseMouse();
        }
        break;
    case WM_KILLFOCUS:
    case WM_ENTERSIZEMOVE:
    case WM_DESTROY:
        PDWindowedReleaseMouse();
        break;
    case WM_MOVE:
    case WM_SIZE:
        if (gWindowed_mouse_clipped) {
            ClipMouseToClientArea(pHwnd);
        }
        break;
    default:
        break;
    }
    return 0;
}

void PDWindowedClientToGame(POINT* pPoint) {
    RECT rect;

    if (!gPD_windowed) {
        return;
    }
    if (GetClientRect((HWND)gHWnd, &rect) && rect.right > 0 && rect.bottom > 0
        && (rect.right != WINDOWED_GAME_WIDTH || rect.bottom != WINDOWED_GAME_HEIGHT)) {
        pPoint->x = MulDiv(pPoint->x, WINDOWED_GAME_WIDTH, rect.right);
        pPoint->y = MulDiv(pPoint->y, WINDOWED_GAME_HEIGHT, rect.bottom);
    }
    if (pPoint->x < 0) {
        pPoint->x = 0;
    } else if (pPoint->x >= WINDOWED_GAME_WIDTH) {
        pPoint->x = WINDOWED_GAME_WIDTH - 1;
    }
    if (pPoint->y < 0) {
        pPoint->y = 0;
    } else if (pPoint->y >= WINDOWED_GAME_HEIGHT) {
        pPoint->y = WINDOWED_GAME_HEIGHT - 1;
    }
}

#endif /* REC2_WINDOWED_MODE */
