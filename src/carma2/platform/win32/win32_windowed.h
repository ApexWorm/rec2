/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#ifndef C2_WIN32_WINDOWED_H
#define C2_WIN32_WINDOWED_H

/*
 * Windowed mode (-WINDOW or -WINDOW=WxH) for the HW (D3D) edition.
 * Not part of the original game: only available in non-matching builds.
 */
#if defined(REC2_HW) && !defined(REC2_MATCHING)
#define REC2_WINDOWED_MODE 1
#endif

#ifdef REC2_WINDOWED_MODE

#include <windows.h>

extern int gPD_windowed;

int PDWindowedParseArgument(const char* pArgument);

HWND PDWindowedCreateWindow(HINSTANCE pInstance, const char* pClass_name, const char* pTitle);

void PDWindowedHookRenderer(const char* pRenderer);

int PDWindowedWndProc(HWND pHwnd, UINT pMsg, WPARAM pWParam, LPARAM pLParam, LRESULT* pResult);

void PDWindowedClientToGame(POINT* pPoint);

void PDWindowedReleaseMouse(void);

#endif

#endif /* C2_WIN32_WINDOWED_H */
