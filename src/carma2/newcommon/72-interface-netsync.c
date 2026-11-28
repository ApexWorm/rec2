/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "72-interface-netsync.h"

#include "72-interface.h"
#include "72-interface-loadgame.h"
#include "72-interface-main.h"
#include "72-interface-network.h"
#include "72-interface-network_options.h"
#include "72-interface-networksummary.h"
#include "72-interface-newgame.h"
#include "72-interface-options.h"
#include "72-interface-quit.h"
#include "72-interface-startgame.h"
#include "72-interface-wrecks.h"


// GLOBAL: CARMA2_HW 0x0061bad0
// GLOBAL: CARMA2_SW 0x00616a00
// GLOBAL: CARMA2_CHEAT 0x00622350
tFrontend_spec gFrontend_NETSYNC = {
    "NetSync",
    0,
    28,
    NetSync_Infunc,
    0,
    NetSync_MenuHandler,
    &gFrontend_MAIN,
    0,
    0,
    0,
    0,
    6,
    0,
    {
        { 171, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 14, NetSync_Start, 0, 1, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 21, NetSync_Abort, 0, 1, 17, 18, 0, 0, 0, 0, 1, 1 },
    },
};
