/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#ifndef REC2_SDL3_CRASH_H
#define REC2_SDL3_CRASH_H

#if !defined(REC2_MATCHING) && (defined(_WIN32) || defined(__linux__))
void SDL3InstallCrashCapture(void);
#endif

#endif
