/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "72-interface-startgame.h"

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
#include "72-interface-wrecks.h"


// GLOBAL: CARMA2_HW 0x0059c7e8
// GLOBAL: CARMA2_SW 0x00597718
// GLOBAL: CARMA2_CHEAT 0x005a3068
int gNet_grid_starts[10] = {
    1, 0, 0, 0, 1, 1, 1, 0, 0, 0,
};

// GLOBAL: CARMA2_HW 0x0059c828
// GLOBAL: CARMA2_SW 0x00597758
// GLOBAL: CARMA2_CHEAT 0x005a30a8
tFrontend_spec gFrontend_START_GAME = {
    "StartGame",
    0,
    0,
    StartGameInfunc,
    0,
    FRONTEND_StartGameMenuHandler,
};
