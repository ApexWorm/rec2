/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "72-interface-network_options.h"

#include "72-interface.h"
#include "72-interface-loadgame.h"
#include "72-interface-main.h"
#include "72-interface-netsync.h"
#include "72-interface-network.h"
#include "72-interface-networksummary.h"
#include "72-interface-newgame.h"
#include "72-interface-options.h"
#include "72-interface-quit.h"
#include "72-interface-startgame.h"
#include "72-interface-wrecks.h"


// GLOBAL: CARMA2_HW 0x00610208
// GLOBAL: CARMA2_SW 0x0060b138
// GLOBAL: CARMA2_CHEAT 0x00616a88
tFrontend_spec gFrontend_NETWORK_OPTIONS = {
    "NetworkOptions",
    0,
    33,
    NetOptions_Infunc,
    NetOptions_Outfunc,
    Generic_MenuHandler,
    &gFrontend_MAIN,
    0,
    0,
    0,
    0,
    5,
    0,
    {
        { 156, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 205, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 241, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 242, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 207, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 241, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 242, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 167, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 158, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 159, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 230, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 241, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 242, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 208, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 198, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 199, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 209, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 241, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 242, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 231, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 211, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 212, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 213, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 200, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 232, temp, 0, 0, 17, 18, 0, 0, 0, 0, 0, 1 },
        { 1028, temp, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1027, NetOptions_CreditsRoller, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1027, NetOptions_CreditsRoller, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1027, NetOptions_TargetRoller, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 1027, NetOptions_TargetRoller, 0, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 7, NetOptions_Ok, (tFrontend_spec*)1, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
        { 8, NetOptions_Cancel, (tFrontend_spec*)1, 0, 17, 18, 0, 0, 0, 0, 1, 1 },
    },
};
