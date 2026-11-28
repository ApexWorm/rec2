/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "72-interface-quit.h"

#include "72-interface.h"
#include "72-interface-loadgame.h"
#include "72-interface-main.h"
#include "72-interface-netsync.h"
#include "72-interface-network.h"
#include "72-interface-network_options.h"
#include "72-interface-networksummary.h"
#include "72-interface-newgame.h"
#include "72-interface-options.h"
#include "72-interface-startgame.h"
#include "72-interface-wrecks.h"

// GLOBAL: CARMA2_HW 0x00649df0
// GLOBAL: CARMA2_CHEAT 0x00650670
// GLOBAL: CARMA2_SW 0x00644d20
tFrontend_spec gFrontend_QUIT = {
    "Quit",
    0,
    3,
    Generic_Infunc,
    Generic_Outfunc,
    Generic_MenuHandler,
    &gFrontend_MAIN,
    0,
    0,
    0,
    12,
    0,
    0,
    {
        { 257, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 241, Options_Quit, 0, 2, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 242, temp, (tFrontend_spec*)1, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
    },
};
