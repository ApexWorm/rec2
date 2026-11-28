/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#ifndef C2_PLATFORM_MATCHING_H
#define C2_PLATFORM_MATCHING_H

#ifdef REC2_MATCHING
/* MSVC5 changes register allocation if these declarations are removed or reordered. */
#include <winsock.h>
#include <wsipx.h>
#endif

#endif
