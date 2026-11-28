/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "72-interface-main.h"

#include "72-interface.h"
#include "72-interface-loadgame.h"
#include "72-interface-netsync.h"
#include "72-interface-network.h"
#include "72-interface-network_options.h"
#include "72-interface-networksummary.h"
#include "72-interface-newgame.h"
#include "72-interface-options.h"
#include "72-interface-quit.h"
#include "72-interface-startgame.h"
#include "72-interface-wrecks.h"


// GLOBAL: CARMA2_HW 0x005a80f0
// GLOBAL: CARMA2_SW 0x005a3020
// GLOBAL: CARMA2_CHEAT 0x005ae970
tFrontend_spec gFrontend_MAIN = {
    "Main",
    0,
    26,
    MainMenuInfunc,
    MainMenuOutfunc,
    FRONTEND_MainMenuHandler,
    &gFrontend_OPTIONS,
    0,
    0,
    0,
    2,
    2,
    1,
    {
        { 9, OnePlayerSetup, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 10, MultiplayerSetup, &gFrontend_NETWORK, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1027, testUp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, MainMenuSelectRace, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1, 0, 0, 1, 1 },
        { 1028, MainMenuSelectRace, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1, 0, 0, 1 },
        { 1028, MainMenuSelectRace, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1, 0, 0, 1 },
        { 1028, MainMenuSelectRace, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1, 0, 0, 1 },
        { 1027, testDn, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 15, temp, &gFrontend_OPTIONS, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1026, temp, &gFrontend_CHANGE_CAR, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1026, temp, &gFrontend_CHANGE_CAR, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1026, temp, &gFrontend_CHANGE_CAR, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1026, temp, &gFrontend_CHANGE_CAR, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1026, temp, &gFrontend_CHANGE_CAR, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1026, temp, &gFrontend_CHANGE_CAR, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 12, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, NewGameToggleTyping, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 236, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 14, StartFudge, &gFrontend_NEWGAME, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1025, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1025, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 247, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1025, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
    },
    1,
    {
        { 1, 8, 6, 12, 12, 19 },
    },
};

