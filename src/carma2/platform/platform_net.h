/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#ifndef C2_PLATFORM_NET_H
#define C2_PLATFORM_NET_H

#include "c2_hooks.h"
#include "rec2_types.h"

extern int C2_HOOK_FASTCALL PDNetHostGame(tNet_game_details* pDetails, char* pHost_name, void** pHost_address);
extern tU32 C2_HOOK_FASTCALL PDNetExtractGameID(const tNet_game_details* pDetails);
extern tU32 C2_HOOK_FASTCALL PDNetExtractPlayerID(void);
extern void C2_HOOK_FASTCALL PDNetSetPlayerSystemInfo(tNet_game_player_info* pPlayer, void* pSender_address);

#endif
