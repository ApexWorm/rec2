/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "72-interface-network.h"

#include "72-interface.h"
#include "72-interface-loadgame.h"
#include "72-interface-main.h"
#include "72-interface-netsync.h"
#include "72-interface-network_options.h"
#include "72-interface-networksummary.h"
#include "72-interface-newgame.h"
#include "72-interface-options.h"
#include "72-interface-quit.h"
#include "72-interface-startgame.h"
#include "72-interface-wrecks.h"


// GLOBAL: CARMA2_HW 0x005b39b8
// GLOBAL: CARMA2_SW 0x005ae8e8
// GLOBAL: CARMA2_CHEAT 0x005ba238
tFrontend_spec gFrontend_NETWORK = {
    "Network",
    0,
    31,
    NetworkJoinMenuInfunc,
    NetworkJoinMenuOutfunc,
    FRONTEND_NetworkJoinMenuHandler,
    &gFrontend_MAIN,
    0,
    0,
    0,
    3,
    3,
    2,
    {
        { 152, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 163, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1027, NetGameTypeUp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetSetRaceType, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetSetRaceType, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetSetRaceType, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetSetRaceType, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1027, NetGameTypeDn, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 228, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1027, NetRaceUp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetHostChooseThisRace, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetHostChooseThisRace, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetHostChooseThisRace, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetHostChooseThisRace, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1027, NetRaceDn, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 229, temp, &gFrontend_NETWORK_OPTIONS, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 8, NetCancel, &gFrontend_MAIN, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 154, NetworkStartHost, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 151, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1027, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetJoinChooseThisGame, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetJoinChooseThisGame, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetJoinChooseThisGame, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, NetJoinChooseThisGame, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1027, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 12, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, NetGameToggleTyping, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1026, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 15, temp, &gFrontend_OPTIONS, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 153, NetworkStartJoin, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
    },
};
