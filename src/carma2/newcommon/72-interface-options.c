/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "72-interface-options.h"

#include "72-interface.h"
#include "72-interface-loadgame.h"
#include "72-interface-main.h"
#include "72-interface-netsync.h"
#include "72-interface-network.h"
#include "72-interface-network_options.h"
#include "72-interface-networksummary.h"
#include "72-interface-newgame.h"
#include "72-interface-quit.h"
#include "72-interface-startgame.h"
#include "72-interface-wrecks.h"

// GLOBAL: CARMA2_HW 0x00632c60
// GLOBAL: CARMA2_SW 0x0062db90
// GLOBAL: CARMA2_CHEAT 0x006394e0
tFrontend_spec gFrontend_OPTIONS = {
    "Options",
    0,
    18,
    Options_Infunc,
    Options_Outfunc,
    Generic_MenuHandler,
    &gFrontend_MAIN,
    0,
    0,
    0,
    6,
    0,
    0,
    {
        { 20, Options_AbortRace, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 21, Options_AbortGame, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 22, temp, &gFrontend_CONTROLS, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 237, temp, &gFrontend_GRAPHICS, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 24, temp, &gFrontend_LOAD_GAME, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 25, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
#ifdef REC2_SW
        { 1026, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 1026, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 1026, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
#else
        { 1026, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
#endif
        { 26, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
        { 1026, temp, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 1, 1 },
        { 1026, temp, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1 },
        { 1026, temp, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1 },
        { 27, temp, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
        { 56, Options_MusicOn, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1 },
        { 57, Options_MusicOff, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1 },
        { 7, Options_Ok, (tFrontend_spec*)1, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 28, temp, &gFrontend_QUIT, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
    },
};
