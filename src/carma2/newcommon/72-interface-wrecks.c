/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "72-interface-wrecks.h"

#include "72-interface.h"
#include "72-interface-loadgame.h"
#include "72-interface-main.h"
#include "72-interface-netsync.h"
#include "72-interface-network.h"
#include "72-interface-network_options.h"
#include "72-interface-networksummary.h"
#include "72-interface-newgame.h"
#include "72-interface-options.h"
#include "72-interface-quit.h"
#include "72-interface-startgame.h"


// GLOBAL: CARMA2_HW 0x005f8e68
// GLOBAL: CARMA2_SW 0x005f3d98
// GLOBAL: CARMA2_CHEAT 0x005ff6e8
tFrontend_spec gFrontend_WRECKS = {
    "Wrecks",
    0,
    12,
    WrecksInFunc,
    WrecksOutFunc,
    WrecksUpdateFunc,
    &gFrontend_MAIN,
    0,
    0,
    0,
    0,
    8,
    0,
    {
        { 215, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
        { 1027, ScrollToPrevCar, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1 },
        { 1027, ScrollToNextCar, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1 },
        { 79, temp, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1 },
        { 1028, temp, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1 },
        { 217, temp, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1 },
        { 1028, temp, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1 },
        { 221, BuyCurrentCar, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1 },
        { 7, temp, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1 },
        { 1026, temp, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1 },
    },
};
