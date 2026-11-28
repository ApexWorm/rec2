/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "72-interface-networksummary.h"

#include "72-interface.h"
#include "72-interface-loadgame.h"
#include "72-interface-main.h"
#include "72-interface-netsync.h"
#include "72-interface-network.h"
#include "72-interface-network_options.h"
#include "72-interface-newgame.h"
#include "72-interface-options.h"
#include "72-interface-quit.h"
#include "72-interface-startgame.h"
#include "72-interface-wrecks.h"

// GLOBAL: CARMA2_HW 0x00627398
// GLOBAL: CARMA2_SW 0x006222c8
// GLOBAL: CARMA2_CHEAT 0x0062dc18
tFrontend_spec gFrontend_NETWORK_SUMMARY = {
    "NetworkSummary",
    30000,
    80,
    NetSummary_Infunc,
    Generic_Outfunc,
    NetSummary_MenuHandler,
    &gFrontend_MAIN,
    0,
    0,
    0,
    0,
    7,
    0,
    {
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 1028, temp, 0, 0, 17, 18 },
        { 252, temp, 0, 0, 17, 18 },
        { 251, temp, 0, 0, 17, 18 },
        { 185, temp, 0, 0, 17, 18 },
        { 187, temp, 0, 0, 17, 18 },
        { 182, temp, 0, 0, 17, 18 },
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
        { 184, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 183, temp, 0, 1, 17, 18, 0, 0, 0, 0, 1, 1 },
    },
};
