/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "13-crush1.h"

#include "00-car.h"
#include "01-network.h"
#include "08-loading1.h"
#include "09-funks.h"
#include "15-displays.h"
#include "18-graphics2.h"
#include "23-piping.h"
#include "27-powerup.h"
#include "30-opponent.h"
#include "32-spark.h"
#include "37-brucetrk.h"
#include "41-utility.h"
#include "49-physics.h"
#include "51-smash.h"
#include "52-errors.h"
#include "53-controls.h"
#include "58-crush2.h"
#include "60-phil.h"
#include "65-hull.h"
#include "69-sound.h"
#include "globvars.h"
#include "globvrpb.h"

#include "platform.h"
#include "rec2_macros.h"

#include "c2_math.h"
#include "c2_string.h"

// GLOBAL: CARMA2_HW 0x0058f808
// GLOBAL: CARMA2_SW 0x0058a808
// GLOBAL: CARMA2_CHEAT 0x00594898
const char* gSoftness_names[6] = {
    "very_soft",
    "soft",
    "normal",
    "hard",
    "very_hard",
    "uncrushable",
};

// GLOBAL: CARMA2_HW 0x0058f848
// GLOBAL: CARMA2_SW 0x0058a848
// GLOBAL: CARMA2_CHEAT 0x005948d8
const char* gCrush_type_names[3] = {
    "boring",
    "flap",
    "detach",
};

// GLOBAL: CARMA2_HW 0x0058f820
// GLOBAL: CARMA2_SW 0x0058a820
// GLOBAL: CARMA2_CHEAT 0x005948b0
const char* gEase_of_detachment_names[5] = {
    "very_easy",
    "easy",
    "normal",
    "difficult",
    "very_difficult",
};

// GLOBAL: CARMA2_HW 0x0058f858
// GLOBAL: CARMA2_SW 0x0058a858
// GLOBAL: CARMA2_CHEAT 0x005948e8
const char* gCar_crush_shape_names[2] = {
    "box",
    "poly",
};

// GLOBAL: CARMA2_HW 0x0058f838
// GLOBAL: CARMA2_SW 0x0058a838
// GLOBAL: CARMA2_CHEAT 0x005948c8
const char* gDetach_type_names[] = {
    "normal",
    "stubborn",
    "fully_detach",
    "joint_index",
};

// GLOBAL: CARMA2_HW 0x0058f860
// GLOBAL: CARMA2_SW 0x0058a860
// GLOBAL: CARMA2_CHEAT 0x005948f0
tU16 gUnique_id = 10000;
// GLOBAL: CARMA2_HW 0x0067a290
// GLOBAL: CARMA2_SW 0x00674a00
// GLOBAL: CARMA2_CHEAT 0x00681b40
tCrush_net_detach_list_item gNet_crush_detach_list[8];

// GLOBAL: CARMA2_HW 0x0067b840
// GLOBAL: CARMA2_SW 0x00675fb0
// GLOBAL: CARMA2_CHEAT 0x006830f0
tCrush_net_semi_detach_bit_list_item gNet_crush_semi_detach_bit_list[8];

// GLOBAL: CARMA2_HW 0x0067b7d8
// GLOBAL: CARMA2_SW 0x00675f48
// GLOBAL: CARMA2_CHEAT 0x00683088
tCrush_net_full_detach_bit_list_item gNet_crush_full_detach_bit_list[8];

// GLOBAL: CARMA2_HW 0x00679558
// GLOBAL: CARMA2_SW 0x00673cc8
// GLOBAL: CARMA2_CHEAT 0x00680e08
tCrush_detach_list_item gCrush_detach_list[16];

// GLOBAL: CARMA2_HW 0x0067bd18
// GLOBAL: CARMA2_SW 0x00676488
// GLOBAL: CARMA2_CHEAT 0x006835c8
tCar_damge_crush_list_item gCar_damage_crush_list[8];

// GLOBAL: CARMA2_HW 0x00679698
// GLOBAL: CARMA2_SW 0x00673e08
// GLOBAL: CARMA2_CHEAT 0x00680f48
br_scalar gDistortion_factor;

// GLOBAL: CARMA2_HW 0x006796b0
// GLOBAL: CARMA2_SW 0x00673e20
// GLOBAL: CARMA2_CHEAT 0x00680f60
br_scalar gForce_to_movement_factor;

// GLOBAL: CARMA2_HW 0x00679550
// GLOBAL: CARMA2_SW 0x00673cc0
// GLOBAL: CARMA2_CHEAT 0x00680e00
br_scalar gMax_detach_time_ms;

// GLOBAL: CARMA2_HW 0x006796c8
// GLOBAL: CARMA2_SW 0x00673e38
// GLOBAL: CARMA2_CHEAT 0x00680f78
tCrush_list_item gCrush_lists[8];

// GLOBAL: CARMA2_HW 0x006796bc
// GLOBAL: CARMA2_SW 0x00673e2c
// GLOBAL: CARMA2_CHEAT 0x00680f6c
int gCount_queued_drone_crushes;

// GLOBAL: CARMA2_HW 0x0067bad0
// GLOBAL: CARMA2_SW 0x00676240
// GLOBAL: CARMA2_CHEAT 0x00683380
int gCount_crush_detach_list;

// GLOBAL: CARMA2_HW 0x0067bdfc
// GLOBAL: CARMA2_SW 0x0067656c
int gINT_0067bdfc;

// GLOBAL: CARMA2_HW 0x0067be08
// GLOBAL: CARMA2_SW 0x00676578
// GLOBAL: CARMA2_CHEAT 0x006836b8
tU8 gCrush_data_entry_counter;

// GLOBAL: CARMA2_HW 0x0067bdf0
// GLOBAL: CARMA2_SW 0x00676560
// GLOBAL: CARMA2_CHEAT 0x006836a0
int gCount_net_crush_detach_list;

// GLOBAL: CARMA2_HW 0x0067b838
// GLOBAL: CARMA2_SW 0x00675fa8
// GLOBAL: CARMA2_CHEAT 0x006830e8
int gCount_net_crush_semi_detach_bit_list;

// GLOBAL: CARMA2_HW 0x0067bd60
// GLOBAL: CARMA2_SW 0x006764d0
// GLOBAL: CARMA2_CHEAT 0x00683610
int gCount_net_crush_full_detach_bit_list;

// GLOBAL: CARMA2_HW 0x0067b7cc
// GLOBAL: CARMA2_SW 0x00675f3c
// GLOBAL: CARMA2_CHEAT 0x0068307c
int gCount_car_damage_crush_list;

// GLOBAL: CARMA2_HW 0x006796b8
// GLOBAL: CARMA2_SW 0x00673e28
// GLOBAL: CARMA2_CHEAT 0x00680f68
br_scalar gMin_crush_force;

// GLOBAL: CARMA2_HW 0x0067944c
// GLOBAL: CARMA2_SW 0x00673bbc
// GLOBAL: CARMA2_CHEAT 0x00680cfc
br_scalar gNormal_force_to_detach;

// GLOBAL: CARMA2_HW 0x0067a18c
// GLOBAL: CARMA2_SW 0x006748fc
// GLOBAL: CARMA2_CHEAT 0x00681a3c
br_scalar gMin_bend_angle;

// GLOBAL: CARMA2_HW 0x0067b7b0
// GLOBAL: CARMA2_SW 0x00675f20
// GLOBAL: CARMA2_CHEAT 0x00683060
int gMin_bend_damage;

// GLOBAL: CARMA2_HW 0x0067b7b4
// GLOBAL: CARMA2_SW 0x00675f24
// GLOBAL: CARMA2_CHEAT 0x00683064
br_scalar gFlap_inertia_fudge_biscuit;

// GLOBAL: CARMA2_HW 0x0067b7d0
// GLOBAL: CARMA2_SW 0x00675f40
// GLOBAL: CARMA2_CHEAT 0x00683080
int gMax_split_damage;

// GLOBAL: CARMA2_HW 0x0067bac8
// GLOBAL: CARMA2_SW 0x00676238
// GLOBAL: CARMA2_CHEAT 0x00683378
br_scalar gMin_force_to_split_XZ_per_tonne;

// GLOBAL: CARMA2_HW 0x0067bacc
// GLOBAL: CARMA2_SW 0x0067623c
// GLOBAL: CARMA2_CHEAT 0x0068337c
br_scalar gMax_crush_dist_sq;

// GLOBAL: CARMA2_HW 0x0067be84
// GLOBAL: CARMA2_SW 0x006765f4
// GLOBAL: CARMA2_CHEAT 0x00683734
tU32 gUINT_0067be84;

// GLOBAL: CARMA2_HW 0x0067bd5c
// GLOBAL: CARMA2_SW 0x006764cc
// GLOBAL: CARMA2_CHEAT 0x0068360c
br_scalar gMin_force_to_split_Y_per_tonne;

// GLOBAL: CARMA2_HW 0x0067bd64
// GLOBAL: CARMA2_SW 0x006764d4
// GLOBAL: CARMA2_CHEAT 0x00683614
int gMin_split_damage;

// GLOBAL: CARMA2_HW 0x0067bdec
// GLOBAL: CARMA2_SW 0x0067655c
// GLOBAL: CARMA2_CHEAT 0x0068369c
br_scalar gMax_crush_force;

// GLOBAL: CARMA2_HW 0x0067bdf4
// GLOBAL: CARMA2_SW 0x00676564
// GLOBAL: CARMA2_CHEAT 0x006836a4
int gMax_bend_damage;

// GLOBAL: CARMA2_HW 0x0067bdf8
// GLOBAL: CARMA2_SW 0x00676568
// GLOBAL: CARMA2_CHEAT 0x006836a8
br_scalar gTorque_to_snap_per_tonne;

// GLOBAL: CARMA2_HW 0x0067be00
// GLOBAL: CARMA2_SW 0x00676570
// GLOBAL: CARMA2_CHEAT 0x006836b0
br_scalar gChance_of_bending;

// GLOBAL: CARMA2_HW 0x0067be04
// GLOBAL: CARMA2_SW 0x00676574
// GLOBAL: CARMA2_CHEAT 0x006836b4
br_scalar gChance_of_inverse_buckle;

// GLOBAL: CARMA2_HW 0x0067be78
// GLOBAL: CARMA2_SW 0x006765e8
// GLOBAL: CARMA2_CHEAT 0x00683728
br_vector3 gBatty_gravity;

// GLOBAL: CARMA2_HW 0x0067a190
// GLOBAL: CARMA2_SW 0x00674900
// GLOBAL: CARMA2_CHEAT 0x00681a40
undefined4 gCrush_array_0067a190[10];

// GLOBAL: CARMA2_HW 0x0067b7c8
// GLOBAL: CARMA2_SW 0x00675f38
// GLOBAL: CARMA2_CHEAT 0x00683078
int gCount_net_crush_reattach_bit_list;

// GLOBAL: CARMA2_HW 0x0067be10
// GLOBAL: CARMA2_SW 0x00676580
// GLOBAL: CARMA2_CHEAT 0x006836c0
tCrush_net_reattach_bit_list_item gNet_crush_reattach_bit_list[8];

// GLOBAL: CARMA2_HW 0x00679440
// GLOBAL: CARMA2_SW 0x00673bb0
// GLOBAL: CARMA2_CHEAT 0x00680cf0
undefined4 gDAT_00679440;

// GLOBAL: CARMA2_HW 0x00679444
// GLOBAL: CARMA2_SW 0x00673bb4
// GLOBAL: CARMA2_CHEAT 0x00680cf4
br_vertex* gDAT_00679444;

// GLOBAL: CARMA2_HW 0x006796c0
// GLOBAL: CARMA2_SW 0x00673e30
// GLOBAL: CARMA2_CHEAT 0x00680f70
br_vertex* gDAT_006796c0;

// GLOBAL: CARMA2_HW 0x006796c4
// GLOBAL: CARMA2_SW 0x00673e34
// GLOBAL: CARMA2_CHEAT 0x00680f74
br_vertex* gDAT_006796c4;

typedef struct {
    tU16 vertex1;
    tU16 vertex2;
    tU16 split_vertex1;
    tU16 split_vertex2;
    tU8 needs_update;
    undefined field_0x9;
} tSplit_vertex; /* FIXME: name is a guess */

// GLOBAL: CARMA2_HW 0x0067a3b0
// GLOBAL: CARMA2_SW 0x00674b20
// GLOBAL: CARMA2_CHEAT 0x00681c60
tSplit_vertex gSplit_vertices_0067a3b0[512]; /* FIXME: size is a guess (space up to the next known global) */

// GLOBAL: CARMA2_HW 0x0067be70
// GLOBAL: CARMA2_SW 0x006765e0
// GLOBAL: CARMA2_CHEAT 0x00683720
br_face* gDAT_0067be70;

// GLOBAL: CARMA2_HW 0x006796a0
// GLOBAL: CARMA2_SW 0x00673e10
// GLOBAL: CARMA2_CHEAT 0x00680f50
tCrush_info_buffer gDetached_bit_crush_info_buffer;

// GLOBAL: CARMA2_HW 0x00679448
// GLOBAL: CARMA2_SW 0x00673bb8
// GLOBAL: CARMA2_CHEAT 0x00680cf8
tPhysics_object* gDetached_bit_collision_infos;

// GLOBAL: CARMA2_HW 0x0067bd68
// GLOBAL: CARMA2_SW 0x006764d8
// GLOBAL: CARMA2_CHEAT 0x00683618
tPhysics_joint* gTrack_crush_joints[32] = { 0 };

// GLOBAL: CARMA2_HW 0x0067bde8
// GLOBAL: CARMA2_SW 0x00676558
// GLOBAL: CARMA2_CHEAT 0x00683698
br_scalar gMin_bend_force = 0.f;

// GLOBAL: CARMA2_HW 0x0067b7b8
// GLOBAL: CARMA2_SW 0x00675f28
// GLOBAL: CARMA2_CHEAT 0x00683068
tCrush_info_buffer gSplit_car_crush_info_buffer;

// GLOBAL: CARMA2_HW 0x0067a188
// GLOBAL: CARMA2_SW 0x006748f8
// GLOBAL: CARMA2_CHEAT 0x00681a38
tPhysics_object* gSplit_car_collision_infos;

// GLOBAL: CARMA2_HW 0x006796b4
// GLOBAL: CARMA2_SW 0x00673e24
// GLOBAL: CARMA2_CHEAT 0x00680f64
tPhysics_shape* gGonad_sphere_collision_shape;

// GLOBAL: CARMA2_HW 0x0067bd58
// GLOBAL: CARMA2_SW 0x006764c8
// GLOBAL: CARMA2_CHEAT 0x00683608
int gCount_toggled_doors;

// GLOBAL: CARMA2_HW 0x00679450
// GLOBAL: CARMA2_SW 0x00673bc0
// GLOBAL: CARMA2_CHEAT 0x00680d00
tToggled_door gToggled_doors[16];

// FUNCTION: CARMA2_HW 0x00429bb0
// FUNCTION: CARMA2_SW 0x00429c40
// FUNCTION: CARMA2_CHEAT 0x00429d40
void C2_HOOK_FASTCALL ReadCrushSettings(FILE* pF) {
    char s[256];
    char *result;

    while (1) {
        result = GetALineAndDontArgue(pF, s);
        if (result == NULL) {
            break;
        }
        if (strcmp("START OF CRUSH SETTINGS", s) == 0) {
            break;
        }
    }
    if (result == NULL) {
        PDFatalError("Can't find start of CRUSH SETTINGS in .TXT file");
    }
    if (GetAnInt(pF) != 4) {
        PDFatalError("Wrong version of CRUSH SETTINGS");
    }
    /* CRUSHING */
    gDistortion_factor = GetAScalar(pF);
    gMin_crush_force = GetAScalar(pF);
    gMax_crush_force = GetAScalar(pF);
    gForce_to_movement_factor = GetAScalar(pF);
    gMax_crush_dist_sq = GetAScalar(pF);

    /* SPLITTING */
    gMin_force_to_split_XZ_per_tonne = GetAScalar(pF);
    gMin_force_to_split_Y_per_tonne = GetAScalar(pF);
    gMin_split_damage = GetAnInt(pF);
    gMax_split_damage = GetAnInt(pF);

    /* BUCKLING */
    gChance_of_inverse_buckle = GetAScalar(pF);

    /* FLAPPING AND JOINT SNAPPING */
    gFlap_inertia_fudge_biscuit = GetAScalar(pF);
    gBatty_gravity.v[1] = GetAScalar(pF);
    gTorque_to_snap_per_tonne = GetAScalar(pF);

    /* DETACHING */
    gMax_detach_time_ms = GetAScalar(pF);
    gNormal_force_to_detach = GetAScalar(pF);

    /* BENDING */
    gMin_bend_force = GetAScalar(pF);
    gChance_of_bending = GetAScalar(pF);
    gMin_bend_angle = GetAScalar(pF);
    gMin_bend_damage = GetAnInt(pF);
    gMax_bend_damage = GetAnInt(pF);
    while (1) {
        result = GetALineAndDontArgue(pF, s);
        if (result == NULL) {
            break;
        }
        if (strcmp("END OF CRUSH SETTINGS", s) == 0) {
            break;
        }
    }
    if (result == NULL) {
        PDFatalError("Can't find end of CRUSH SETTINGS in .TXT file");
    }
}

void C2_HOOK_FASTCALL ClearCrushLists(void) {
    tCrush_list_item* list;

    for (list = gCrush_lists; list->car_spec != NULL; list++) {
        list->car_spec = NULL;
    }
}

// FUNCTION: CARMA2_HW 0x00429d90
// FUNCTION: CARMA2_SW 0x00429e20
// FUNCTION: CARMA2_CHEAT 0x00429f20
void C2_HOOK_FASTCALL RemoveCarFromCrushLists(tCar_spec* pCar_spec) {
    int i;
    int new_count;

    C2_HOOK_BUG_ON(sizeof(tCrush_net_detach_list_item) != 0x24);
    C2_HOOK_BUG_ON(sizeof(tCrush_net_semi_detach_bit_list_item) != 0x4c);
    C2_HOOK_BUG_ON(sizeof(tCrush_net_full_detach_bit_list_item) != 0xc);
    C2_HOOK_BUG_ON(sizeof(tCrush_net_reattach_bit_list_item) != 0xc);
    C2_HOOK_BUG_ON(sizeof(tCrush_detach_list_item) != 0x14);
    C2_HOOK_BUG_ON(sizeof(tToggled_door) != 0x10);
    C2_HOOK_BUG_ON(sizeof(tCar_damge_crush_list_item) != 0x8);

    for (i = 0, new_count = 0; i < gCount_net_crush_detach_list; i++) {
        if (gNet_crush_detach_list[i].car != pCar_spec) {
            if (new_count != i) {
                gNet_crush_detach_list[new_count] = gNet_crush_detach_list[i];
            }
            new_count++;
        }
    }
    gCount_net_crush_detach_list = new_count;

    for (i = 0, new_count = 0; i < gCount_net_crush_semi_detach_bit_list; i++) {
        if (gNet_crush_semi_detach_bit_list[i].car != pCar_spec) {
            if (new_count != i) {
                gNet_crush_semi_detach_bit_list[new_count] = gNet_crush_semi_detach_bit_list[i];
            }
            new_count++;
        }
    }
    gCount_net_crush_semi_detach_bit_list = new_count;

    for (i = 0, new_count = 0; i < gCount_net_crush_full_detach_bit_list; i++) {
        if (gNet_crush_full_detach_bit_list[i].car != pCar_spec) {
            if (new_count != i) {
                gNet_crush_full_detach_bit_list[new_count] = gNet_crush_full_detach_bit_list[i];
            }
            new_count++;
        }
    }
    gCount_net_crush_full_detach_bit_list = new_count;

    for (i = 0, new_count = 0; i < gCount_net_crush_reattach_bit_list; i++) {
        if (gNet_crush_reattach_bit_list[i].car != pCar_spec) {
            if (new_count != i) {
                gNet_crush_reattach_bit_list[new_count] = gNet_crush_reattach_bit_list[i];
            }
            new_count++;
        }
    }
    gCount_net_crush_reattach_bit_list = new_count;

    for (i = 0, new_count = 0; i < gCount_crush_detach_list; i++) {
        if (gCrush_detach_list[i].car != pCar_spec) {
            if (new_count != i) {
                gCrush_detach_list[new_count] = gCrush_detach_list[i];
            }
            new_count++;
        }
    }
    gCount_crush_detach_list = new_count;

    for (i = 0, new_count = 0; i < gCount_toggled_doors; i++) {
        if (gToggled_doors[i].car != pCar_spec) {
            if (new_count != i) {
                gToggled_doors[new_count] = gToggled_doors[i];
            }
            new_count++;
        }
    }
    gCount_toggled_doors = new_count;

    for (i = 0, new_count = 0; i < gCount_car_damage_crush_list; i++) {
        if (gCar_damage_crush_list[i].car != pCar_spec) {
            if (new_count != i) {
                gCar_damage_crush_list[new_count] = gCar_damage_crush_list[i];
            }
            new_count++;
        }
    }
    gCount_car_damage_crush_list = new_count;
}

// FUNCTION: CARMA2_HW 0x00429fa0
// FUNCTION: CARMA2_SW 0x0042a030
// FUNCTION: CARMA2_CHEAT 0x0042a130
void C2_HOOK_FASTCALL InitCrushSystems(void) {
    int i;

    memset(gCrush_array_0067a190, 0, sizeof(gCrush_array_0067a190));
    gDAT_00679440 = 0;
    gDetached_bit_crush_info_buffer.capacity = 16;
    gDetached_bit_crush_info_buffer.crush_infos = BrMemAllocate(gDetached_bit_crush_info_buffer.capacity * sizeof(tNon_car_spec), kMem_crush_data);
    gDetached_bit_collision_infos = BrMemAllocate(gDetached_bit_crush_info_buffer.capacity * sizeof(tPhysics_object), kMem_crush_data);
    for (i = 0; i < gDetached_bit_crush_info_buffer.capacity; i++) {
        gDetached_bit_crush_info_buffer.crush_infos[i].tumble_factor = 1.0f;
        gDetached_bit_crush_info_buffer.crush_infos[i].tumble_threshold = 0.28985506f;
        gDetached_bit_crush_info_buffer.crush_infos[i].collision_info = &gDetached_bit_collision_infos[i];
        gDetached_bit_collision_infos[i].shape = (tPhysics_shape*)AllocateShapePolyhedron(16, kMem_crush_data);
    }
    gDetached_bit_crush_info_buffer.driver = eDriver_detached_bit;
    for (i = 0; i < (int)REC2_ASIZE(gTrack_crush_joints); i++) {
        gTrack_crush_joints[i] = AllocatePhysicsJoint(3, kMem_crush_data);
    }
    gSplit_car_crush_info_buffer.capacity = 3;
    gSplit_car_crush_info_buffer.crush_infos = BrMemAllocate(gSplit_car_crush_info_buffer.capacity * sizeof(tNon_car_spec), kMem_crush_data);
    gSplit_car_collision_infos = BrMemAllocate(gSplit_car_crush_info_buffer.capacity * sizeof(tPhysics_object), kMem_crush_data);
    for (i = 0; i < gSplit_car_crush_info_buffer.capacity; i++) {
        int j;
        tPhysics_shape* shape = NULL;

        gSplit_car_crush_info_buffer.crush_infos[i].tumble_factor = 0.0f;
        gSplit_car_crush_info_buffer.crush_infos[i].collision_info = &gSplit_car_collision_infos[i];
        for (j = 0; j < 4; j++) {
            tPhysics_shape* polyhedron = (tPhysics_shape*)AllocateShapePolyhedron(16, kMem_crush_data);

            if (shape != NULL) {
                shape->common.next = polyhedron;
            } else {
                gSplit_car_collision_infos[i].shape = polyhedron;
            }
            shape = polyhedron;
        }
        if (shape != NULL) {
            shape->common.next = NULL;
        }
    }
    gSplit_car_crush_info_buffer.driver = eDriver_split_car;
    gGonad_sphere_collision_shape = (tPhysics_shape*)AllocateShapeSphere(kMem_crush_data);
}

// FUNCTION: CARMA2_HW 0x0042a190
// FUNCTION: CARMA2_SW 0x0042a220
void C2_HOOK_FASTCALL ResetCrushSystems(void) {
    int i;

    for (i = 0; i < (int)REC2_ASIZE(gTrack_crush_joints); i++) {
        gTrack_crush_joints[i]->type = eJoint_none;
    }
    gDetached_bit_crush_info_buffer.field_0x8 = 0;
    gSplit_car_crush_info_buffer.field_0x8 = 0;
    ClearCrushLists();
    gCount_queued_drone_crushes = 0;
    gCount_crush_detach_list = 0;
    gINT_0067bdfc = 0;
    gCount_toggled_doors = 0;
    gCrush_data_entry_counter = 0;
    gCount_net_crush_detach_list = 0;
    gCount_net_crush_semi_detach_bit_list = 0;
    gCount_net_crush_full_detach_bit_list = 0;
    gCount_net_crush_reattach_bit_list = 0;
    gCount_car_damage_crush_list = 0;
}

// FUNCTION: CARMA2_HW 0x0042a550
// FUNCTION: CARMA2_SW 0x0042a5e0
// FUNCTION: CARMA2_CHEAT 0x0042a6e0
void C2_HOOK_FASTCALL ReadCrushData(FILE* pF, tCar_crush_buffer_entry* pCar_crush_buffer_entry, tBrender_storage* pBrender_storage) {
    int i;

    C2_HOOK_BUG_ON(REC2_ASIZE(gSoftness_names) != 6);
    C2_HOOK_BUG_ON(REC2_ASIZE(gCrush_type_names) != 3);
    C2_HOOK_BUG_ON(REC2_ASIZE(gEase_of_detachment_names) != 5);
    C2_HOOK_BUG_ON(REC2_ASIZE(gCar_crush_shape_names) != 2);
    C2_HOOK_BUG_ON(REC2_ASIZE(gDetach_type_names) != 4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tCar_crush_detach_data, shape_points, 16 * sizeof(int));

    GetAString(pF, pCar_crush_buffer_entry->actor_name);
    if (strlen(pCar_crush_buffer_entry->actor_name) < 4) {
        PDFatalError("Less than 4 chars in car actor identifier");
    }
    DRstrlwr(pCar_crush_buffer_entry->actor_name);
    switch (GetALineAndInterpretCommand(pF, gSoftness_names, REC2_ASIZE(gSoftness_names))) {
    case eSoftness_VerySoft:
        pCar_crush_buffer_entry->softness_factor = 4.0f;
        break;
    case eSoftness_Soft:
        pCar_crush_buffer_entry->softness_factor = 2.0f;
        break;
    default:
        pCar_crush_buffer_entry->softness_factor = 1.0f;
        break;
    case eSoftness_Hard:
        pCar_crush_buffer_entry->softness_factor = 0.5f;
        break;
    case eSoftness_VeryHard:
        pCar_crush_buffer_entry->softness_factor = 0.25f;
        break;
    case eSoftness_Uncrushable:
        pCar_crush_buffer_entry->softness_factor = 0.0f;
        break;
    }
    pCar_crush_buffer_entry->id = gCrush_data_entry_counter;
    gCrush_data_entry_counter++;

    switch (GetALineAndInterpretCommand(pF, gCrush_type_names, REC2_ASIZE(gCrush_type_names))) {
    case eCrushType_Flap:
        C2_HOOK_BUG_ON(sizeof(tCar_crush_flap_data) != 0x2c);
        pCar_crush_buffer_entry->flap_data = BrMemAllocate(sizeof(tCar_crush_flap_data), kMem_crush_data);
        pCar_crush_buffer_entry->flap_data->hinge0 = GetAnInt(pF);
        pCar_crush_buffer_entry->flap_data->hinge1 = GetAnInt(pF);
        pCar_crush_buffer_entry->flap_data->hinge2 = GetAnInt(pF);
        pCar_crush_buffer_entry->flap_data->field_0x4 = 0;
        pCar_crush_buffer_entry->flap_data->field_0x2 = 0;
        pCar_crush_buffer_entry->flap_data->field_0x6 = BR_ANGLE_DEG(90);
        pCar_crush_buffer_entry->flap_data->field_0x8 = BR_ANGLE_DEG(90);
        pCar_crush_buffer_entry->flap_data->kev_o_flap = GetAnInt(pF);
        pCar_crush_buffer_entry->flap_data->field_0x14 = 1;
        pCar_crush_buffer_entry->flap_data->field_0x15 = 0;
        pCar_crush_buffer_entry->flap_data->field_0x18 = 0;
        if (strstr(pCar_crush_buffer_entry->actor_name, "door") != NULL || strstr(pCar_crush_buffer_entry->actor_name, "dor") != NULL) {
            pCar_crush_buffer_entry->flap_data->is_door = 1;
        } else {
            pCar_crush_buffer_entry->flap_data->is_door = 0;
        }
        C2_HOOK_BUG_ON(sizeof(tCar_crush_detach_data) != 0x88);
        pCar_crush_buffer_entry->detach_data = BrMemAllocate(sizeof(tCar_crush_detach_data), kMem_crush_data);
        pCar_crush_buffer_entry->detach_data->field_0x0 = 0.f;
        switch (GetALineAndInterpretCommand(pF, gEase_of_detachment_names, REC2_ASIZE(gEase_of_detachment_names))) {
        case eEaseOfDetachment_VeryEasy:
            pCar_crush_buffer_entry->detach_data->force = gNormal_force_to_detach * 0.25f;
            break;
        case eEaseOfDetachment_Easy:
            pCar_crush_buffer_entry->detach_data->force = gNormal_force_to_detach * 0.5f;
            break;
        case eEaseOfDetachment_Normal:
        default:
            pCar_crush_buffer_entry->detach_data->force = gNormal_force_to_detach;
            break;
        case eEaseOfDetachment_Hard:
            pCar_crush_buffer_entry->detach_data->force = gNormal_force_to_detach * 2.0f;
            break;
        case eEaseOfDetachment_VeryHard:
            pCar_crush_buffer_entry->detach_data->force = gNormal_force_to_detach * 4.0f;
            break;
        }
        if (pCar_crush_buffer_entry->flap_data->kev_o_flap) {
            pCar_crush_buffer_entry->detach_data->type = eDetachType_kev_o_flap;
        } else {
            pCar_crush_buffer_entry->detach_data->type = eDetachType_fully_detachable;
        }
        switch (GetALineAndInterpretCommand(pF, gCar_crush_shape_names, REC2_ASIZE(gCar_crush_shape_names))) {
        case eCarCrushShape_poly:
            pCar_crush_buffer_entry->detach_data->count_shape_points = GetAnInt(pF);
            for (i = 0; i < pCar_crush_buffer_entry->detach_data->count_shape_points; i++) {
                pCar_crush_buffer_entry->detach_data->shape_points[i] = GetAnInt(pF);
            }
            break;
        case eCarCrushShape_box:
        default:
            pCar_crush_buffer_entry->detach_data->count_shape_points = 0;
            break;
        }
        pCar_crush_buffer_entry->detach_data->field_0x28 = 0;
        break;
    case eCrushType_Detach:
        C2_HOOK_BUG_ON(sizeof(tCar_crush_detach_data) != 0x88);
        pCar_crush_buffer_entry->detach_data = BrMemAllocate(sizeof(tCar_crush_detach_data), kMem_crush_data);
        pCar_crush_buffer_entry->detach_data->field_0x0 = 0.f;
        switch (GetALineAndInterpretCommand(pF, gEase_of_detachment_names, REC2_ASIZE(gEase_of_detachment_names))) {
        case eEaseOfDetachment_VeryEasy:
            pCar_crush_buffer_entry->detach_data->force = gNormal_force_to_detach * 0.25f;
            break;
        case eEaseOfDetachment_Easy:
            pCar_crush_buffer_entry->detach_data->force = gNormal_force_to_detach * 0.5f;
            break;
        case eEaseOfDetachment_Normal:
        default:
            pCar_crush_buffer_entry->detach_data->force = gNormal_force_to_detach;
            break;
        case eEaseOfDetachment_Hard:
            pCar_crush_buffer_entry->detach_data->force = gNormal_force_to_detach * 2.0f;
            break;
        case eEaseOfDetachment_VeryHard:
            pCar_crush_buffer_entry->detach_data->force = gNormal_force_to_detach * 4.0f;
            break;
        }
        pCar_crush_buffer_entry->detach_data->type = GetALineAndInterpretCommand(pF, gDetach_type_names, REC2_ASIZE(gDetach_type_names));
        if (pCar_crush_buffer_entry->detach_data->type == eDetachType_joint_index) {
            pCar_crush_buffer_entry->detach_data->field_0x30 = GetAnInt(pF);
        }
        switch (GetALineAndInterpretCommand(pF, gCar_crush_shape_names, REC2_ASIZE(gCar_crush_shape_names))) {
        case eCarCrushShape_poly:
            pCar_crush_buffer_entry->detach_data->count_shape_points = GetAnInt(pF);
            if (pCar_crush_buffer_entry->detach_data->count_shape_points > (int)REC2_ASIZE(pCar_crush_buffer_entry->detach_data->shape_points)) {
                PDFatalError("Too many sample points in crush data");
            }
            for (i = 0; i < pCar_crush_buffer_entry->detach_data->count_shape_points; i++) {
                pCar_crush_buffer_entry->detach_data->shape_points[i] = GetAnInt(pF);
            }
            break;
        case eCarCrushShape_box:
        default:
            pCar_crush_buffer_entry->detach_data->count_shape_points = 0;
            break;
        }
        pCar_crush_buffer_entry->detach_data->field_0x28 = 0;
        break;
    }
    if (gNet_mode != eNet_mode_none && pCar_crush_buffer_entry->detach_data != NULL) {
        pCar_crush_buffer_entry->detach_data->count_shape_points = 0;
    }
    pCar_crush_buffer_entry->field_0x2c = 0;
    ReadSmashableData(pF, pCar_crush_buffer_entry, pBrender_storage);
}

// FUNCTION: CARMA2_HW 0x0042a220
// FUNCTION: CARMA2_SW 0x0042a2b0
// FUNCTION: CARMA2_CHEAT 0x0042a3b0
intptr_t C2_HOOK_CDECL CreateDefaultCrushDataCB(br_actor* pActor, void* pData) {
    tUser_crush_data* user_crush;

    C2_HOOK_BUG_ON(sizeof(tCar_crush_buffer_entry) != 0x40);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tCar_crush_buffer_entry, actor_name, 0x10);

    if (pActor->type != BR_ACTOR_MODEL) {
        return 0;
    }
    user_crush = pActor->user;
    if (user_crush == NULL || user_crush->crush_data != NULL || user_crush->groove != NULL) {
        return 0;
    }
    user_crush->crush_data = BrMemAllocate(sizeof(tCar_crush_buffer_entry), kMem_crush_data);
    strncpy(user_crush->crush_data->actor_name, pActor->identifier, sizeof(user_crush->crush_data->actor_name) - 1);
    user_crush->crush_data->id = 0xe9;
    user_crush->crush_data->softness_factor = 1.f;
    user_crush->crush_data->field_0x2c = 0;
    return 0;
}

// FUNCTION: CARMA2_HW 0x0042a210
// FUNCTION: CARMA2_SW 0x0042a2a0
// FUNCTION: CARMA2_CHEAT 0x0042a3a0
void C2_HOOK_FASTCALL CreateDefaultCrushData(br_actor* pActor, tCar_spec* pCar_spec) {
    DRActorEnumRecurse(pActor, CreateDefaultCrushDataCB, pCar_spec);
}

// ReadMasterCrushData

// LoadCrushDataFile

// LinkCrushDataToActor

// LinkCrushDataToActors

// FUNCTION: CARMA2_HW 0x0042a940
// FUNCTION: CARMA2_SW 0x0042a9d0
// FUNCTION: CARMA2_CHEAT 0x0042aad0
void C2_HOOK_FASTCALL LinkCarCrushDatas(br_actor* pActor, tCar_crush_buffer* pBuffer) {
    DRActorEnumRecurse(pActor, LinkCarCrushData, pBuffer);
}

// FUNCTION: CARMA2_HW 0x0042a950
// FUNCTION: CARMA2_SW 0x0042a9e0
// FUNCTION: CARMA2_CHEAT 0x0042aae0
intptr_t C2_HOOK_CDECL LinkCarCrushData(br_actor* pActor, void* pData) {
    int i;
    tUser_crush_data* user_crush;
    tCar_crush_buffer* car_crush_buffer;

    car_crush_buffer = pData;
    user_crush = pActor->user;
    if (user_crush == NULL) {
        return 0;
    }
    user_crush->crush_data = NULL;
    for (i = 0; i < car_crush_buffer->count_entries; i++) {
        if (car_crush_buffer->entries[i] != NULL && DRStricmp(car_crush_buffer->entries[i]->actor_name, pActor->identifier) == 0) {
            user_crush->crush_data = car_crush_buffer->entries[i];
            return 0;
        }
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x0042ac70
// FUNCTION: CARMA2_SW 0x0042ad00
// FUNCTION: CARMA2_CHEAT 0x0042ae00
intptr_t C2_HOOK_CDECL AccumulateSquashVertices(br_actor* pActor, void* pData) {
    tAccumulateSquashVertices_UserData* context = pData;
    tUser_crush_data* crush_data = pActor->user;

    if (crush_data != NULL && crush_data->crush_data != NULL) {
        int i;

        for (i = 0; i < REC2_ASIZE(crush_data->models); i++) {
            if (crush_data->models[i] != NULL) {
                context->count_vertices += crush_data->models[i]->nvertices;
            }
        }
    }
    return 0;
}

// InitModelMasterCrushData

// FUNCTION: CARMA2_HW 0x0042a9b0
// FUNCTION: CARMA2_SW 0x0042aa40
// FUNCTION: CARMA2_CHEAT 0x0042ab40
void C2_HOOK_FASTCALL InitNetworkShapesStuff(tCar_crush_spec* pCar_crush) {
    int i;

    C2_HOOK_BUG_ON(sizeof(tCar_crush_network_shapes) != 0x60);

    pCar_crush->field_0x24 = 0;
    pCar_crush->field_0x26 = 0;
    if (gNet_mode == eNet_mode_host) {
        pCar_crush->network_stuff = BrMemAllocate(sizeof(tCar_crush_network_shapes), kMem_crush_data);
        for (i = 1; i < gNumber_of_net_players; i++) {
            pCar_crush->network_stuff->items[i - 1].network_id = gNet_players[i].ID;
            pCar_crush->network_stuff->items[i - 1].field_0x4 = 0;
        }
    }
}

// FUNCTION: CARMA2_HW 0x0042acb0
// FUNCTION: CARMA2_SW 0x0042ad40
// FUNCTION: CARMA2_CHEAT 0x0042ae40
int C2_HOOK_CDECL IncreasingCompare(const void* pValue1, const void* pValue2) {
    if (*(const float*)pValue1 < *(const float*)pValue2) {
        return -1;
    } else if (*(const float*)pValue1 == *(const float*)pValue2) {
        return 0;
    } else {
        return 1;
    }
}

// FUNCTION: CARMA2_HW 0x0042ace0
// FUNCTION: CARMA2_SW 0x0042ad70
// FUNCTION: CARMA2_CHEAT 0x0042ae70
int C2_HOOK_CDECL DecreasingCompare(const void* pValue1, const void* pValue2) {
    if (*(const float*)pValue1 > *(const float*)pValue2) {
        return -1;
    } else if (*(const float*)pValue1 == *(const float*)pValue2) {
        return 0;
    } else {
        return 1;
    }
}

// FUNCTION: CARMA2_HW 0x0042b4c0
// FUNCTION: CARMA2_SW 0x0042b550
// FUNCTION: CARMA2_CHEAT 0x0042b650
tU16 C2_HOOK_FASTCALL CrushLimitNumber(const br_vector3* pPoint, const tCar_crush_limits* pLimits, const tCar_crush_count_limits* pCount_limits, int* pInvalid) {
    int number;
    int i;
    int mi;
    int ma;

    *pInvalid = 1;
    number = 0;
    for (i = REC2_ASIZE(pPoint->v) - 1; i >= 0; i--) {
        for (mi = 0; mi < pCount_limits->counts[i][1] - 1; mi++) {
            if (pPoint->v[i] < pLimits->limits[i][1].values[mi]) {
                *pInvalid = 0;
                break;
            }
        }
        number = (number << 2) | mi;
        for (ma = 0; ma < pCount_limits->counts[i][0] - 1; ma++) {
            if (pLimits->limits[i][0].values[ma] < pPoint->v[i]) {
                *pInvalid = 0;
                break;
            }
        }
        number = (number << 2) | ma;
    }
    return (tU16)number;
}

// SoftnessOfNearestPointCB

// FUNCTION: CARMA2_HW 0x0042b760
// FUNCTION: CARMA2_SW 0x0042b7f0
// FUNCTION: CARMA2_CHEAT 0x0042b8f0
intptr_t C2_HOOK_FASTCALL DRActorEnumRecurseWithTranslation(br_actor* pActor, br_vector3* pDelta, tDRActorEnumRecurseWithTranslation_cbfn* pCallback, void* pContext) {
    br_vector3 delta;
    intptr_t result;
    br_actor* a;

    if (pDelta != NULL) {
        BrVector3Add(&delta, &pActor->t.t.translate.t, pDelta);
    } else {
        BrVector3Set(&delta, 0.0f, 0.0f, 0.0f);
    }
    result = pCallback(pActor, &delta, pContext);
    if (result != 0) {
        return result;
    }
    for (a = pActor->children; a != NULL; a = a->next) {
        result = DRActorEnumRecurseWithTranslation(a, &delta, pCallback, pContext);
        if (result != 0) {
            return result;
        }
    }
    return 0;
}

// SoftnessOfNearestPoint

// SetUpShapeLimitingStuff

// CopyShapePolyhedron

// InitShapeStuff

// InitPhysMasterCrushData

// CheckHingePointOrder

// FindNearestVertex

// DistanceToBounds

// FindNearestParentVertex

// SetUpSemiDetachJointStuff

// InitPhysCrushDataCB

// InitPhysCrushData

// CalculateReferencePoints

// FUNCTION: CARMA2_HW 0x0042be20
// FUNCTION: CARMA2_SW 0x0042beb0
// FUNCTION: CARMA2_CHEAT 0x0042bfc0
intptr_t C2_HOOK_CDECL InitModelCrushDataCB(br_actor* pActor, void* pData) {
    tUser_crush_data* user_crush_data;
    tCar_crush_detach_data* detach_data;

    user_crush_data = pActor->user;
    if (user_crush_data != NULL && user_crush_data->models[0] != NULL
            && user_crush_data->crush_data != NULL && (detach_data = user_crush_data->crush_data->detach_data) != NULL) {
        tUser_crush_data* parent_user_crush_data;
        br_model* model;
        br_model* parent_model;
        tU16 i;
        float d_min, d_max;
        br_vector3 min_v, max_v;

        model = user_crush_data->models[0];
        parent_user_crush_data = pActor->parent->user;
        parent_model = parent_user_crush_data->models[0];
        d_max = d_min = BR_SCALAR_MAX;
        BrMatrix34ApplyP(&min_v, &model->bounds.min, &pActor->t.t.mat);
        BrMatrix34ApplyP(&max_v, &model->bounds.max, &pActor->t.t.mat);

        for (i = 0; i < parent_model->nvertices; i++) {
            float d;
            br_vector3 delta;

            BrVector3Sub(&delta, &min_v, &parent_model->vertices[i].p);
            d = BrVector3LengthSquared(&delta);
            if (d < d_min) {
                detach_data->min_vertex = i;
                d_min = d;
            }
            BrVector3Sub(&delta, &max_v, &parent_model->vertices[i].p);
            d = BrVector3LengthSquared(&delta);
            if (d < d_max) {
                detach_data->max_vertex = i;
                d_max = d;
            }
        }
    }
    return 0;
}

// InitModelCrushData

// FUNCTION: CARMA2_HW 0x0042c300
// FUNCTION: CARMA2_SW 0x0042c390
// FUNCTION: CARMA2_CHEAT 0x0042c4a0
float C2_HOOK_FASTCALL PointEdgeDistSq(const br_vector3* pP, const br_vector3* pA, const br_vector3* pB) {
    br_vector3 pAB;
    br_vector3 pAP;
    br_vector3 pProj;
    float proj;

    BrVector3Sub(&pAB, pB, pA);
    BrVector3Sub(&pAP, pP, pA);
    proj = BrVector3Dot(&pAP, &pAB) / BrVector3Dot(&pAB, &pAB);
    if (!(proj >= 0.0f)) {
        proj = 0.0f;
    } else if (proj > 1.0f) {
        proj = 1.0f;
    }
    BrVector3Scale(&pProj, &pAB, proj);
    BrVector3Add(&pProj, &pProj, pA);
    BrVector3Sub(&pProj, pP, &pProj);
    return BrVector3LengthSquared(&pProj);
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// STUB: CARMA2_HW 0x0042c0e0
// STUB: CARMA2_SW 0x0042c170
// STUB: CARMA2_CHEAT 0x0042c280
void C2_HOOK_FASTCALL SetFlapCheckVertices(tCar_crush_flap_data* pFlap_data, const br_model* pModel, tModel_detail_vertex_data* pVertex_data) {
    NOT_IMPLEMENTED();
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

void C2_HOOK_FASTCALL InitModelVertexData(tModel_detail_vertex_data* pVertex_data, br_model* pModel, int pDetail_level, tCar_crush_buffer_entry* pCrush_data, tCar_crush_spec* pCar_crush_spec) {
    int invalid;
    int i;

    for (i = 0; i < pModel->nvertices; i++) {
        CompressVector3(&pVertex_data[i].p, &pModel->vertices[i].p, -10.0f, 10.0f);
        pVertex_data[i].limit_number = CrushLimitNumber(&pModel->vertices[i].p, &pCar_crush_spec->limits, &pCar_crush_spec->count_limits, &invalid);
    }
    if (pDetail_level == 0) {
        if (pCrush_data->flap_data != NULL) {
            SetFlapCheckVertices(pCrush_data->flap_data, pModel, pVertex_data);
        }
    }
}

// FUNCTION: CARMA2_HW 0x0042bf80
// FUNCTION: CARMA2_SW 0x0042c010
// FUNCTION: CARMA2_CHEAT 0x0042c120
intptr_t C2_HOOK_CDECL InitVertexDataCB(br_actor* pActor, void* pData) {
    tUser_crush_data* user_crush_data;
    tCar_crush_buffer_entry* crush_data;
    tCar_spec* car_spec;
    tCar_crush_spec* car_crush_spec;
    tUser_detail_level_model* model_user_data;
    br_model* model;
    int i;

    C2_HOOK_BUG_ON(sizeof(tModel_detail_vertex_data) != 10);

    user_crush_data = pActor->user;
    car_spec = pData;
    if (user_crush_data == NULL || (crush_data = user_crush_data->crush_data) == NULL || (car_crush_spec = car_spec->car_crush_spec) == NULL) {
        return 0;
    }
    for (i = 0; i < car_spec->count_detail_levels; i++) {
        model = user_crush_data->models[i];
        if (model != NULL && model->nvertices != 0 && (model_user_data = model->user) != NULL) {
            model_user_data->field_0x4 = BrMemAllocate(model->nvertices * sizeof(tModel_detail_vertex_data), kMem_crush_data);
            InitModelVertexData(model_user_data->field_0x4, model, i, crush_data, car_crush_spec);
            if (i == 0) {
                LinkSmashies(pActor, crush_data, model_user_data->field_0x4);
            }
        }
    }
    return 0;
}

// InitVertexData

// CheckWheelPositions

// InitPhysModCrushData

// FUNCTION: CARMA2_HW 0x0042c420
// FUNCTION: CARMA2_SW 0x0042c4b0
// FUNCTION: CARMA2_CHEAT 0x0042c5c0
void C2_HOOK_FASTCALL DisposeMasterCrushData(tCar_crush_spec* pCar_crush, tCar_spec* pCar) {
    int i;

    if (pCar_crush != NULL) {
        BrActorFree(pCar_crush->actor);
        if (pCar_crush->field_0x1cc != NULL) {
            BrMemFree(pCar_crush->field_0x1cc);
        }
        for (i = 0; i < pCar_crush->count_shapes; i++) {
            BrMemFree(pCar_crush->field_0x4[i].field_0x18);
            BrMemFree(pCar_crush->field_0x4[i].field_0x0);
            BrMemFree(pCar_crush->field_0x4[i].field_0x4);
        }
        BrMemFree(pCar_crush->field_0x4);
        pCar->collision_info->shape = pCar_crush->field_0xc;
        if (pCar_crush->network_stuff != NULL) {
            BrMemFree(pCar_crush->network_stuff);
        }
        for (i = 0; i < (int)REC2_ASIZE(pCar_crush->field_0x564); i++) {
            BrMemFree(pCar_crush->field_0x564[i]);
        }
        BrMemFree(pCar_crush);
    }
}

// FUNCTION: CARMA2_HW 0x0042c4f0
// FUNCTION: CARMA2_SW 0x0042c580
// FUNCTION: CARMA2_CHEAT 0x0042c690
void C2_HOOK_FASTCALL DisposeCrushData(tCar_crush_buffer_entry* pCrush_data) {

    if (pCrush_data != NULL) {
        if (pCrush_data->flap_data != NULL) {
            BrMemFree(pCrush_data->flap_data);
        }
        if (pCrush_data->detach_data != NULL) {
            BrMemFree(pCrush_data->detach_data);
        }
        DisposeSmashData(pCrush_data);
        BrMemFree(pCrush_data);
    }
}

// FUNCTION: CARMA2_HW 0x0042c530
// FUNCTION: CARMA2_SW 0x0042c5c0
// FUNCTION: CARMA2_CHEAT 0x0042c6d0
void C2_HOOK_FASTCALL DisposeVertexData(tModel_detail_vertex_data* pVertex_data) {

    if (pVertex_data != NULL) {
        BrMemFree(pVertex_data);
    }
}

// BuckleTheBugger

// FUNCTION: CARMA2_HW 0x0042cc40
// FUNCTION: CARMA2_SW 0x0042ccc0
// FUNCTION: CARMA2_CHEAT 0x0042cde0
int C2_HOOK_FASTCALL OutsideEdgeLine(const br_vector3* pPoint, const br_vector3* pA, const br_vector3* pDirection, const br_vector3* pInside) {
    br_vector3 direction;
    br_vector3 offset;
    br_vector3 inside_offset;

    BrVector3Normalise(&direction, pDirection);
    BrVector3Sub(&offset, pPoint, pA);
    /* FIXME: The original recomputes the dot product after each component changes, using a modified direction. */
    BrVector3Scale(&direction, &direction, BrVector3Dot(&offset, &direction));
    BrVector3Sub(&offset, &offset, &direction);
    BrVector3Sub(&inside_offset, pInside, pA);
    return !(BrVector3Dot(&offset, &inside_offset) >= 0.0f);
}

// FUNCTION: CARMA2_HW 0x0042ca30
// FUNCTION: CARMA2_SW 0x0042cab0
// FUNCTION: CARMA2_CHEAT 0x0042cbd0
float C2_HOOK_FASTCALL PointTriangleDistSq(const br_vector3* pP, const br_vector3* pA, const br_vector3* pB, const br_vector3* pC) {
    br_vector3 ab;
    br_vector3 bc;
    br_vector3 ca;
    br_vector3 normal;
    br_vector3 offset;
    br_vector3 projected;
    float distance;

    BrVector3Sub(&ab, pB, pA);
    BrVector3Sub(&bc, pC, pB);
    BrVector3Sub(&ca, pA, pC);
    BrVector3Cross(&normal, &ab, &bc);
    BrVector3Normalise(&normal, &normal);
    BrVector3Sub(&offset, pP, pA);
    distance = BrVector3Dot(&offset, &normal);
    BrVector3Scale(&projected, &normal, distance);
    BrVector3Sub(&projected, pP, &projected);
    if (OutsideEdgeLine(&projected, pA, &ab, pC)) {
        return PointEdgeDistSq(pP, pA, pB);
    }
    if (OutsideEdgeLine(&projected, pB, &bc, pA)) {
        return PointEdgeDistSq(pP, pB, pC);
    }
    if (OutsideEdgeLine(&projected, pA, &ca, pB)) {
        return PointEdgeDistSq(pP, pA, pC);
    }
    return REC2_SQR(distance);
}

// FUNCTION: CARMA2_HW 0x0042ce00
// FUNCTION: CARMA2_SW 0x0042ce70
// FUNCTION: CARMA2_CHEAT 0x0042cfa0
float C2_HOOK_FASTCALL PointRectDistSq(const br_vector3* pP, const br_vector3* pA, const br_vector3* pB, const br_vector3* pC) {
    const br_vector3* origin;
    br_vector3 u;
    br_vector3 v;
    br_vector3 offset;
    br_vector3 closest;
    float u_scale;
    float v_scale;

    origin = pA;
    BrVector3Sub(&u, pC, pA);
    BrVector3Sub(&v, pB, pA);
    if (fabs(BrVector3Dot(&u, &v)) > 0.001f) {
        origin = pB;
        BrVector3Sub(&u, pC, pB);
        BrVector3Sub(&v, pA, pB);
        if (fabs(BrVector3Dot(&u, &v)) > 0.001f) {
            origin = pC;
            BrVector3Sub(&u, pB, pC);
            BrVector3Sub(&v, pA, pC);
        }
    }
    BrVector3Sub(&offset, pP, origin);
    v_scale = BrVector3Dot(&offset, &v) / BrVector3LengthSquared(&v);
    u_scale = BrVector3Dot(&offset, &u) / BrVector3LengthSquared(&u);
    if (!(v_scale >= 0.0f)) {
        v_scale = 0.0f;
    } else if (v_scale > 1.0f) {
        v_scale = 1.0f;
    }
    if (!(u_scale >= 0.0f)) {
        u_scale = 0.0f;
    } else if (u_scale > 1.0f) {
        u_scale = 1.0f;
    }
    closest.v[0] = u_scale * u.v[0] + v_scale * v.v[0] + origin->v[0];
    closest.v[1] = u_scale * u.v[1] + v_scale * v.v[1] + origin->v[1];
    closest.v[2] = u_scale * u.v[2] + v_scale * v.v[2] + origin->v[2];
    BrVector3Sub(&offset, &closest, pP);
    return BrVector3LengthSquared(&offset);
}

// PointSimplexDistSq

// FUNCTION: CARMA2_HW 0x0042c8b0
// FUNCTION: CARMA2_SW 0x0042c930
// FUNCTION: CARMA2_CHEAT 0x0042ca50
float C2_HOOK_FASTCALL DistSq(const br_vector3* pP, int pCount, const br_vector3* pVertices) {
    br_vector3 offset;
    float closest_distance;
    int i;

    switch (pCount) {
    case 0:
        return 0.0f;
    case 1:
        BrVector3Sub(&offset, pP, &pVertices[0]);
        return BrVector3LengthSquared(&offset);
    case 2:
        return PointEdgeDistSq(pP, &pVertices[0], &pVertices[1]);
    case 3:
        return PointTriangleDistSq(pP, &pVertices[0], &pVertices[1], &pVertices[2]);
    case 4:
        return PointRectDistSq(pP, &pVertices[0], &pVertices[1], &pVertices[2]);
    default:
        break;
    }

    closest_distance = BR_SCALAR_MAX;
    for (i = 0; i < pCount; i++) {
        int j;

        for (j = i + 1; j < pCount; j++) {
            int k;

            for (k = j + 1; k < pCount; k++) {
                float distance;

                distance = PointTriangleDistSq(pP, &pVertices[i], &pVertices[j], &pVertices[k]);
                if (!(distance >= closest_distance)) {
                    closest_distance = distance;
                }
            }
        }
    }
    return closest_distance;
}

// LimitImpactScale

// FUNCTION: CARMA2_HW 0x00436850
// FUNCTION: CARMA2_SW 0x00436880
// FUNCTION: CARMA2_CHEAT 0x00436a50
float C2_HOOK_FASTCALL GetImpactScale(const br_vector3* pP, int pCount, const br_vector3* pVertices, float pMax_dist_sq) {
    float dist_sq;

    dist_sq = DistSq(pP, pCount, pVertices);
    if (dist_sq > gMax_crush_dist_sq) {
        return 0.0f;
    } else {
        return 1.0f - (float)sqrt(dist_sq / pMax_dist_sq);
    }
}

// FUNCTION: CARMA2_HW 0x0042d0e0
// FUNCTION: CARMA2_SW 0x0042d150
// FUNCTION: CARMA2_CHEAT 0x0042d280
int C2_HOOK_FASTCALL TooFarToCrush(const br_model* pModel, int pCount, const br_vector3* pVertices, float pMax_dist_sq) {
    br_vector3 diagonal;
    float threshold;

    BrVector3Sub(&diagonal, &pModel->bounds.max, &pModel->bounds.min);
    threshold = BrVector3LengthSquared(&diagonal) + pMax_dist_sq;
    if (DistSq(&pModel->bounds.min, pCount, pVertices) > threshold
        || DistSq(&pModel->bounds.max, pCount, pVertices) > threshold) {
        return 1;
    } else {
        return 0;
    }
}

// FUNCTION: CARMA2_HW 0x00436890
// FUNCTION: CARMA2_SW 0x004368c0
// FUNCTION: CARMA2_CHEAT 0x00436a90
int C2_HOOK_FASTCALL NearestAxis(const br_vector3* pVector) {

    if ((float)fabs(pVector->v[0]) > 0.707107f) {
        return 0;
    } else if ((float)fabs(pVector->v[1]) > 0.707107f) {
        return 1;
    } else {
        return 2;
    }
}

// CrushModel

// PossibleShockSmash

// CrushModels

// CrushPoint

// FUNCTION: CARMA2_HW 0x004368d0
// FUNCTION: CARMA2_SW 0x00436900
// FUNCTION: CARMA2_CHEAT 0x00436ad0
void C2_HOOK_FASTCALL ClipPointToLimits(br_vector3* pPoint, tU16 pLimit_bits, const tCar_crush_limits* pLimits) {
    int i;

    for (i = 0; i < (int)REC2_ASIZE(pPoint->v); i++) {
        if (pPoint->v[i] < pLimits->limits[i][0].values[pLimit_bits & 0x3]) {
            pPoint->v[i] = pLimits->limits[i][0].values[pLimit_bits & 0x3];
            pLimit_bits >>= 4;
        } else {
            pLimit_bits >>= 2;
            if (pPoint->v[i] > pLimits->limits[i][1].values[pLimit_bits & 0x3]) {
                pPoint->v[i] = pLimits->limits[i][1].values[pLimit_bits & 0x3];
            }
            pLimit_bits >>= 2;
        }
    }
}

// CrushCollisionShapes

// SimpleCrushCarModelsCB

// SimpleCrushCar

// CrushCar

// SendCrush

// FUNCTION: CARMA2_HW 0x00436940
// FUNCTION: CARMA2_SW 0x00436970
// FUNCTION: CARMA2_CHEAT 0x00436b40
void C2_HOOK_FASTCALL CompressCrush(tCompressed_car_crush* pDest, const tCar_crush* pSrc) {
    int i;

    pDest->count = (tU8)pSrc->count;
    for (i = 0; i < pSrc->count; i++) {
        CompressVector3(&pDest->vectors[i], &pSrc->vectors[i], -2.5f, 2.5f);
    }
    pDest->field_0x1a = DRScalarToU16(pSrc->field_0x40, 0.0f, 10.0f);
    CompressVector3(&pDest->field_0x1c, &pSrc->field_0x44, -1.0f, 1.0f);
    pDest->field_0x24 = pSrc->field_0x50;
}

// FUNCTION: CARMA2_HW 0x004369c0
// FUNCTION: CARMA2_SW 0x004369f0
// FUNCTION: CARMA2_CHEAT 0x00436bc0
void C2_HOOK_FASTCALL ExpandCrush(tCar_crush* pDest, const tCompressed_car_crush* pSrc) {
    tU8 i;

    pDest->count = pSrc->count;
    ExpandVector3(&pDest->vectors[0], &pSrc->vectors[0], -2.5f, 2.5f);
    BrVector3Copy(&pDest->field_0x34, &pDest->vectors[0]);
    for (i = 1; i < pSrc->count; i++) {
        ExpandVector3(&pDest->vectors[i], &pSrc->vectors[i], -2.5f, 2.5f);
        BrVector3Accumulate(&pDest->field_0x34, &pDest->vectors[i]);
    }
    BrVector3Set(&pDest->field_0x34, pDest->field_0x34.v[0] / pDest->count, pDest->field_0x34.v[1] / pDest->count, pDest->field_0x34.v[2] / pDest->count);
    pDest->field_0x40 = DRU16ToScalar(pSrc->field_0x1a, 0.0f, 10.0f);
    ExpandVector3(&pDest->field_0x44, &pSrc->field_0x1c, -1.0f, 1.0f);
    pDest->field_0x50 = pSrc->field_0x24;
}

// RemoveDuplicatePoints

// SimpleCrushModel

// CrushDrone

// CrushDroneObject

// DoDroneCrushing

// FUNCTION: CARMA2_HW 0x0042d390
// FUNCTION: CARMA2_SW 0x0042d400
// FUNCTION: CARMA2_CHEAT 0x0042d530
void C2_HOOK_FASTCALL AddDroneCrush(tQueued_drone_crush_item* pCrush, const br_vector3* pVector, float pScale, int pCount, const br_vector3* pPoints) {
    int i;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tQueued_drone_crush_item, points, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_MEMBER_SIZE(tQueued_drone_crush_item, points, 0x30);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tQueued_drone_crush_item, field_0x34, 0x34);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tQueued_drone_crush_item, field_0x38, 0x38);

    if (pCount > (int)REC2_ASIZE(pCrush->points)) {
        pCount = REC2_ASIZE(pCrush->points);
    }
    BrVector3Copy(&pCrush->field_0x38, pVector);
    pCrush->field_0x34 = pScale;
    pCrush->count = pCount;
    for (i = 0; i < pCrush->count; i++) {
        BrVector3Copy(&pCrush->points[i], &pPoints[i]);
    }
}

// QueueDroneCrush

// DoCrushing

// FUNCTION: CARMA2_HW 0x0042d770
// FUNCTION: CARMA2_SW 0x0042d7e0
// FUNCTION: CARMA2_CHEAT 0x0042d910
void C2_HOOK_FASTCALL SetCrush(tCar_crush* pCrush, int pCount_vectors, br_vector3* pVectors, br_vector3* pVector1, br_vector3* pVector2, float pScalar, tU32 pValue) {
    int i;

    pCrush->count = pCount_vectors;
    for (i = 0; i < pCount_vectors; i++) {
        BrVector3Copy(&pCrush->vectors[i], &pVectors[i]);
    }
    BrVector3Copy(&pCrush->field_0x34, pVector1);
    BrVector3Copy(&pCrush->field_0x44, pVector2);
    pCrush->field_0x40 = pScalar;
    pCrush->field_0x50 = pValue;
}

// QueueCarCrush

// FUNCTION: CARMA2_HW 0x0042d7e0
// FUNCTION: CARMA2_SW 0x0042d850
// FUNCTION: CARMA2_CHEAT 0x0042d980
void C2_HOOK_FASTCALL SetBitForDetachment(br_actor* pActor, tCar_spec* pCar, float pArg3, int pArg4) {
    tUser_crush_data* user_crush;
    tCar_crush_detach_data* detach_data;
    int i;
    tU32 time;

    C2_HOOK_BUG_ON(REC2_ASIZE(gCrush_detach_list) != 16);

    if (gCount_crush_detach_list != REC2_ASIZE(gCrush_detach_list)
            && (gNet_mode == eNet_mode_none || gNet_mode == eNet_mode_host)
            && pActor != NULL
            && (user_crush = pActor->user) != NULL
            && user_crush->crush_data != NULL
            && (detach_data = user_crush->crush_data->detach_data) != NULL) {
        for (i = 0; i < gCount_crush_detach_list; i++) {
            if (gCrush_detach_list[i].actor == pActor) {
                return;
            }
        }
        for (i = 0; i < pCar->car_crush_spec->field_0x270; i++) {
            if (pCar->car_crush_spec->field_0x274[i].field_0x0 == pActor) {
                return;
            }
        }
        gCrush_detach_list[gCount_crush_detach_list].actor = pActor;
        gCrush_detach_list[gCount_crush_detach_list].car = pCar;
        gCrush_detach_list[gCount_crush_detach_list].field_0x8 = pArg3;
        if (pArg4) {
            gCrush_detach_list[gCount_crush_detach_list].time = gPHIL_last_physics_tick;
        } else {
            time = gUINT_0067be84 + 1000;
            if (gPHIL_last_physics_tick > time) {
                time = gPHIL_last_physics_tick;
            }
            gCrush_detach_list[gCount_crush_detach_list].time = time;
        }
        if (gCrush_detach_list[gCount_crush_detach_list].time > gUINT_0067be84) {
            gUINT_0067be84 = gCrush_detach_list[gCount_crush_detach_list].time;
        }
        gCrush_detach_list[gCount_crush_detach_list].field_0x10 = detach_data->type == eDetachType_fully_detachable;
        gCount_crush_detach_list++;
    }
}

// FUNCTION: CARMA2_HW 0x0042d8f0
// FUNCTION: CARMA2_SW 0x0042d960
// FUNCTION: CARMA2_CHEAT 0x0042da90
void C2_HOOK_FASTCALL SetFlappage(br_actor* pActor, tCar_spec* pCar, int pFlags, float pScalar) {
    int i;

    C2_HOOK_BUG_ON(REC2_ASIZE(gToggled_doors) != 16);

    if (gCount_toggled_doors != REC2_ASIZE(gToggled_doors)) {
        for (i = 0; i < gCount_toggled_doors; i++) {
            if (gToggled_doors[i].actor == pActor) {
                return;
            }
        }
        gToggled_doors[gCount_toggled_doors].actor = pActor;
        gToggled_doors[gCount_toggled_doors].car = pCar;
        gToggled_doors[gCount_toggled_doors].field_0x8 = pFlags;
        gToggled_doors[gCount_toggled_doors].field_0xc = pScalar;
        gCount_toggled_doors += 1;
    }
}

inline tU16 C2_HOOK_FASTCALL GetUniqueID(void) {

    if (gUnique_id == 20000) {
        gUnique_id = 10000;
    }
    return gUnique_id++;
}

inline void C2_HOOK_FASTCALL InitializeCollisionInfo(tNon_car_spec* pNon_car, br_actor* pActor, tCar_spec* pCar) {

    pNon_car->collision_info->actor = pActor;
    pNon_car->car_master_actor = pActor;
    pNon_car->field_0x4 = 0;
    pNon_car->field_0xc4 = -1.0f;
    if (gNet_mode != eNet_mode_none) {
        pNon_car->car_ID = pCar->car_ID;
    } else {
        pNon_car->car_ID = GetUniqueID();
    }
    pNon_car->field_0xc8 = pCar;
}

inline void C2_HOOK_FASTCALL RemoveBit(br_actor* pActor, tCar_spec* pCar) {

    if (pCar->car_crush_spec->field_0x494 != REC2_ASIZE(pCar->car_crush_spec->field_0x498)) {
        PipeSingleRelink(NULL, pActor);
        BrActorRemove(pActor);
        pCar->car_crush_spec->field_0x498[pCar->car_crush_spec->field_0x494] = pActor;
        pCar->car_crush_spec->field_0x494++;
    }
}

inline void C2_HOOK_FASTCALL RemoveNonCarChildren(tNon_car_spec* pNon_car) {
    tPhysics_object* child;
    tPhysics_object* next;
    tNon_car_spec* non_car;
    tUser_crush_data* user_crush;

    for (child = pNon_car->collision_info->child; child != NULL; child = next) {
        next = child->next;
        non_car = child->actor->type_data;
        child->actor->type_data = NULL;
        user_crush = child->actor->user;
        RemoveBit(child->actor, user_crush->crush_data->detach_data->field_0x2c);
        non_car->driver = eDriver_non_car_unused_slot;
        PhysicsRemoveObject(child);
    }
}

inline void C2_HOOK_FASTCALL RemoveNonCar(tNon_car_spec* pNon_car) {
    int i;

    for (i = 0; i < gNum_active_non_cars; i++) {
        if (gActive_non_car_list[i] == pNon_car) {
            break;
        }
    }
    if (i == gNum_active_non_cars) {
#ifdef REC2_CHEAT
        PDEnterDebugger("Trying to remove non_car which isn't on any list known to man");
#endif
    } else {
        gNum_active_non_cars--;
        for (; i < gNum_active_non_cars; i++) {
            gActive_non_car_list[i] = gActive_non_car_list[i + 1];
        }
    }
    pNon_car->driver = eDriver_non_car_unused_slot;
    pNon_car->car_master_actor->type_data = NULL;
    PHILRemoveObject(pNon_car->collision_info);
}

// FUNCTION: CARMA2_HW 0x0042f170
// FUNCTION: CARMA2_SW 0x0042f1c0
// FUNCTION: CARMA2_CHEAT 0x0042f320
tNon_car_spec* C2_HOOK_FASTCALL GetNonCar(tCrush_info_buffer* pBuffer, br_actor* pActor, tCar_spec* pCar) {
    int i;
    int index;
    tNon_car_spec* non_car;

    for (i = 0; i < pBuffer->capacity; i++) {
        if (pBuffer->crush_infos[i].driver == eDriver_non_car_unused_slot) {
            break;
        }
    }
    if (i == pBuffer->capacity) {
        if (gPHIL_doing_physics) {
            return NULL;
        }
        index = pBuffer->field_0x8;
        for (i = 0; i < pBuffer->capacity; i++) {
            if (pBuffer->crush_infos[index].driver != eDriver_non_car) {
                break;
            }
            index = (index + 1) % pBuffer->capacity;
        }
        if (i == pBuffer->capacity) {
            return NULL;
        }
        non_car = &pBuffer->crush_infos[index];
        pBuffer->field_0x8 = (pBuffer->field_0x8 + 1) % pBuffer->capacity;
        non_car->car_master_actor->type_data = NULL;
        PipeSingleNonCar((tU16)non_car->car_ID, non_car->car_master_actor);
        PipeSingleRelink(NULL, non_car->car_master_actor);
        BrActorRemove(non_car->car_master_actor);
        RemoveNonCarChildren(non_car);
        RemoveNonCar(non_car);
    } else {
        non_car = &pBuffer->crush_infos[i];
    }
    pActor->type_data = non_car;
    non_car->driver = pBuffer->driver;
    InitializeCollisionInfo(non_car, pActor, pCar);
    non_car->collision_info->owner = non_car;
    non_car->collision_info->flags_0x238 = 1;
    non_car->collision_info->field_0x1a0 = 0xffff;
    non_car->collision_info->field_0x1a4 = 0;
    return non_car;
}

// GetNonCarObject

inline void C2_HOOK_FASTCALL SetRelationsDoingNothingFlags(tPhysics_object* pObject, int pFlag) {

    while (pObject->parent != NULL) {
        pObject = pObject->parent;
    }
    SetHierarchyDoingNothingFlag(pObject, pFlag);
}

// FUNCTION: CARMA2_HW 0x004336f0
// FUNCTION: CARMA2_SW 0x00433720
// FUNCTION: CARMA2_CHEAT 0x004338d0
void C2_HOOK_FASTCALL SetUpDetachedBitObject(tPhysics_object* pObject, br_actor* pActor, br_model* pModel, tCar_crush_detach_data* pDetach_data, tCar_crush_spec* pCar_crush, br_bounds3* pBounds, tPhysics_object* pCar_object) {
    tPhysics_shape* shape;
    tUser_crush_data* user_crush;
    br_vector3* car_bounds[2];
    br_vector3 bb_min;
    br_vector3 bb_max;
    br_vector3 pos;
    br_vector3 tv;
    br_scalar dist;
    br_scalar min_dist;
    br_scalar dx2;
    br_scalar dy2;
    br_scalar dz2;
    int i;
    int nearest;

    pObject->actor = pActor;
    if (pBounds != NULL) {
        pObject->shape->common.type = kCollisionShapeType_Box;
        DRBoundsCopy(&pObject->shape->common.bb, pBounds);
    } else if (pDetach_data->type == 4) {
        shape = pObject->shape;
        pObject->shape = (tPhysics_shape*)pCar_crush->field_0x4[pDetach_data->field_0x78].field_0x0;
        pCar_crush->field_0x4[pDetach_data->field_0x78].field_0x0 = &shape->polyhedron;
        pCar_crush->field_0x4[pDetach_data->field_0x78].field_0x8 = 1;
        pCar_crush->expand_bounding_box |= 0x1;
    } else if (pDetach_data->count_shape_points > 0) {
        switch (NPointConvexHullUsingSample(&pObject->shape->polyhedron.polyhedron, pModel, 8, pDetach_data->count_shape_points, pDetach_data->shape_points)) {
        case 0:
            pObject->shape->common.type = kCollisionShapeType_Polyhedron;
            GetBoundsFromPointList(pObject->shape->polyhedron.polyhedron.points, pObject->shape->polyhedron.polyhedron.count_points, &pObject->shape->common.bb);
            break;
        case 2:
            pObject->shape->common.type = kCollisionShapeType_Wireframe_Polyhedron;
            GetBoundsFromPointList(pObject->shape->polyhedron.polyhedron.points, pObject->shape->polyhedron.polyhedron.count_points, &pObject->shape->common.bb);
            break;
        default:
            pObject->shape->common.type = kCollisionShapeType_Box;
            DRBoundsCopy(&pObject->shape->common.bb, &pModel->bounds);
            break;
        }
    } else {
        pObject->shape->common.type = kCollisionShapeType_Box;
        DRBoundsCopy(&pObject->shape->common.bb, &pModel->bounds);
    }
    DRBoundsCopy(&pObject->bb1, &pObject->shape->common.bb);
    DRBoundsCopy(&pObject->bb2, &pObject->shape->common.bb);
    car_bounds[0] = &pCar_object->bb1.min;
    car_bounds[1] = &pCar_object->bb1.max;
    user_crush = pActor->user;
    pObject->M = user_crush->crush_data->field_0x24;
    BrVector3Scale(&bb_min, &pObject->bb1.min, 0.5f);
    BrVector3Scale(&bb_max, &pObject->bb1.max, 0.5f);
    BrVector3Add(&pObject->cmpos, &bb_min, &bb_max);
    BrMatrix34ApplyP(&pos, &pObject->cmpos, &pObject->actor->t.t.mat);
    DrMatrix34ApplyLPInverse(&tv, &pos, &pCar_object->actor->t.t.mat);
    nearest = 0;
    min_dist = BR_SCALAR_MAX;
    for (i = 0; i < 6; i++) {
        if (i != 2) {
            dist = (br_scalar)fabs(tv.v[i >> 1] - car_bounds[i & 1]->v[i >> 1]);
            if (dist < min_dist) {
                min_dist = dist;
                nearest = i;
            }
        }
    }
    if (nearest & 1) {
        pObject->cmpos.v[nearest >> 1] = (pObject->cmpos.v[nearest >> 1] + pObject->bb1.max.v[nearest >> 1]) * 0.5f;
    } else {
        pObject->cmpos.v[nearest >> 1] = (pObject->cmpos.v[nearest >> 1] + pObject->bb1.min.v[nearest >> 1]) * 0.5f;
    }
    dx2 = REC2_SQR(pObject->bb1.max.v[0] - pObject->bb1.min.v[0]);
    dy2 = REC2_SQR(pObject->bb1.max.v[1] - pObject->bb1.min.v[1]);
    dz2 = REC2_SQR(pObject->bb1.max.v[2] - pObject->bb1.min.v[2]);
    pObject->I.v[2] = pObject->M * (dx2 + dy2) / 12.0f;
    pObject->I.v[1] = pObject->M * (dz2 + dx2) / 12.0f;
    pObject->I.v[0] = pObject->M * (dy2 + dz2) / 12.0f;
    BrMatrix34ApplyV(&pos, &pCar_object->omega, &pCar_object->actor->t.t.mat);
    BrMatrix34TApplyV(&pObject->omega, &pos, &pObject->actor->t.t.mat);
    BrMatrix34ApplyP(&pos, &pCar_object->cmpos, &pCar_object->actor->t.t.mat);
    DrMatrix34ApplyLPInverse(&tv, &pos, &pObject->actor->t.t.mat);
    BrVector3Sub(&pos, &pObject->cmpos, &tv);
    BrVector3Cross(&pObject->v, &pObject->omega, &pos);
    BrMatrix34ApplyV(&pos, &pObject->v, &pObject->actor->t.t.mat);
    BrVector3Add(&pObject->v, &pos, &pCar_object->v);
    BrVector3SetFloat(&pObject->field_0x54, 0.0f, -0.4f / WORLD_SCALE, 0.0f);
    pObject->box_face_ref = gFace_num__car - 2;
    SetRelationsDoingNothingFlags(pObject, 0);
    pObject->flags |= 0x100;
    pObject->field_0x261 = 0;
    pObject->message_time = 0;
    pObject->field_0x49c = 1;
    pObject->uid = user_crush->crush_data->id;
    pObject->auto_special_volume = pCar_object->auto_special_volume;
    pObject->last_special_volume = pCar_object->last_special_volume;
    pObject->water_d = pCar_object->water_d;
}

// SetUpSemiDetachedBitJoint

// BitIsInBentPartOfCar

// SetUpFlapJoint

// FUNCTION: CARMA2_HW 0x0042d950
// FUNCTION: CARMA2_SW 0x0042d9c0
// FUNCTION: CARMA2_CHEAT 0x0042daf0
void C2_HOOK_FASTCALL MakeModelMaterialsDoubleSided(br_model* pModel) {
    int g;

    if (pModel == NULL) {
        return;
    }
    for (g = 0; g < pModel->prepared->ngroups; g++) {
        br_material* material = pModel->faces[*pModel->prepared->groups[g].face_user].material;

        if (material != NULL && !(material->flags & BR_MATF_TWO_SIDED)) {
            material->flags |= BR_MATF_TWO_SIDED;
            BrMaterialUpdate(material, BR_MATU_RENDERING);
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// STUB: CARMA2_HW 0x00434320
// STUB: CARMA2_SW 0x00434350
// STUB: CARMA2_CHEAT 0x00434510
intptr_t C2_HOOK_CDECL CheckFlapAngles(br_actor* pActor, void* pContext) {
    NOT_IMPLEMENTED();
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x0042d9b0
// FUNCTION: CARMA2_SW 0x0042da20
// FUNCTION: CARMA2_CHEAT 0x0042db50
void C2_HOOK_FASTCALL MakeModelMaterialsSingleSided(br_model* pModel) {
    int g;

    if (pModel == NULL) {
        return;
    }
    for (g = 0; g < pModel->prepared->ngroups; g++) {
        br_material* mat = pModel->faces[*pModel->prepared->groups[g].face_user].material;

        if (mat != NULL && (mat->flags & BR_MATF_TWO_SIDED) && mat->identifier != NULL && mat->identifier[0] == 'S') {
            mat->flags &= ~BR_MATF_TWO_SIDED;
            BrMaterialUpdate(mat, BR_MATU_RENDERING);
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x00434010
// FUNCTION: CARMA2_SW 0x00434040
// FUNCTION: CARMA2_CHEAT 0x004341f0
void C2_HOOK_FASTCALL ReAttachBit(tCar_spec* pCar_spec, br_actor* pActor_arg2, br_actor* pActor_arg3, tPhysics_object* pObject) {
    tUser_crush_data* user_crush;
    tCar_crush_buffer_entry* crush_data;
    tCar_crush_detach_data* detach_data;
    tCar_crush_flap_data* flap_data;
    tCar_crush_spec* car_crush;
    tNon_car_spec* non_car;
    tPhysics_shape* shape;
    br_model* model;
    br_vector3 neg;

    user_crush = pActor_arg3->user;
    if (user_crush == NULL) {
        return;
    }
    crush_data = user_crush->crush_data;
    if (crush_data == NULL) {
        return;
    }
    detach_data = crush_data->detach_data;
    if (detach_data == NULL) {
        return;
    }
    if (detach_data->field_0x28 == 0) {
        return;
    }
    car_crush = pCar_spec->car_crush_spec;
    non_car = pActor_arg3->type_data;
    if (non_car != NULL) {
        pActor_arg3->type_data = NULL;
        non_car->driver = eDriver_non_car_unused_slot;
        if (pObject != NULL) {
            PhysicsRemoveObject(pObject);
            if (pObject->physics_joint1 != NULL) {
                pObject->physics_joint1->type = eJoint_none;
                pObject->physics_joint1 = NULL;
            }
            if (detach_data->type == 4) {
                shape = pObject->shape;
                pObject->shape = (tPhysics_shape*)car_crush->field_0x4[detach_data->field_0x78].field_0x0;
                car_crush->field_0x4[detach_data->field_0x78].field_0x0 = &shape->polyhedron;
                car_crush->field_0x4[detach_data->field_0x78].field_0x8 = 0;
                car_crush->expand_bounding_box |= 0x1;
            }
        } else {
            PipeSingleNonCar((tU16)non_car->car_ID, pActor_arg3);
            RemoveNonCar(non_car);
        }
    }
    PipeSingleRelink(pActor_arg2, pActor_arg3);
    if (pActor_arg3->parent != NULL) {
        ActorRelink(pActor_arg2, pActor_arg3);
    } else {
        BrActorAdd(pActor_arg2, pActor_arg3);
    }
    flap_data = crush_data->flap_data;
    if (flap_data != NULL && !flap_data->kev_o_flap) {
        BrVector3Negate(&neg, &((tUser_crush_data*)pActor_arg3->user)->models[0]->vertices[flap_data->hinge0].p);
        BrMatrix34Translate(&pActor_arg3->t.t.mat, neg.v[0], neg.v[1], neg.v[2]);
        model = ((tUser_crush_data*)pActor_arg2->user)->models[0];
        BrMatrix34PostTranslate(&pActor_arg3->t.t.mat, model->vertices[flap_data->field_0xc].p.v[0], model->vertices[flap_data->field_0xc].p.v[1], model->vertices[flap_data->field_0xc].p.v[2]);
        PipeSingleFlap(pActor_arg3, -flap_data->field_0x4);
        flap_data->field_0x4 = 0;
        SetFlappage(pActor_arg3, pCar_spec, 0x1, 0.0f);
        CheckFlapAngles(pActor_arg3, NULL);
    } else {
        BrMatrix34Identity(&pActor_arg3->t.t.mat);
        PipeSingleIdentity(pActor_arg3);
        if (flap_data != NULL) {
            flap_data->field_0x0 = 0;
        }
    }
    PipeSingleDSModel(1, user_crush->models[0]);
    pActor_arg3->model = user_crush->models[0];
    if (gProgram_state.racing && pObject == NULL) {
        DRS3StartSound3D(gCar_outlet, 5251,
            &pCar_spec->collision_info->actor->t.t.translate.t, &gZero_v__car,
            1, 255, IRandomBetween(S3_FIXED_INT(0.875f), S3_FIXED_INT(1.125f)), S3_FIXED_INT(1));
    }
    if (user_crush->groove != NULL) {
        PipeSingleGrooveOnOff(1, pActor_arg3, 3);
        EnableGroovidelic(pActor_arg3, 3);
        PipeSingleTransformType(pActor_arg3, BR_TRANSFORM_MATRIX34_LP);
        pActor_arg3->t.type = BR_TRANSFORM_MATRIX34_LP;
    }
    detach_data->field_0x28 = 0;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x00433b90
// FUNCTION: CARMA2_SW 0x00433bc0
// FUNCTION: CARMA2_CHEAT 0x00433d70
void C2_HOOK_FASTCALL CentreModelOnPoint(br_model* pModel, const br_vector3* pPoint) {
    br_vector3 centre;
    br_vector3 offset;
    tU16 i;

    BrVector3Add(&centre, &pModel->bounds.max, &pModel->bounds.min);
    BrVector3Scale(&centre, &centre, 0.5f);
    BrVector3Sub(&offset, pPoint, &centre);
    for (i = 0; i < pModel->nvertices; i++) {
        BrVector3Accumulate(&pModel->vertices[i].p, &offset);
    }
    SetModelForUpdate(pModel);
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// STUB: CARMA2_HW 0x00436d60
// STUB: CARMA2_SW 0x00436d90
// STUB: CARMA2_CHEAT 0x00436f60
tPhysics_object* C2_HOOK_FASTCALL SemiDetachBit(tCar_spec* pCar, br_actor* pActor, float pArg3, int* pArg4, br_vector3* pP1, br_bounds3* pBounds, br_vector3* pP2, br_vector3* pP3) {
    NOT_IMPLEMENTED();
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x0042dbd0
// FUNCTION: CARMA2_SW 0x0042dc40
// FUNCTION: CARMA2_CHEAT 0x0042dd70
int C2_HOOK_FASTCALL GetSDBJointPosAndBounds(br_vector3* pP1, br_vector3* pP2, br_vector3* pP3, br_bounds3* pBounds, br_actor* pActor) {
    tUser_crush_data* user_crush;
    br_model* model;
    tCar_crush_buffer_entry* crush_data;
    tCar_crush_detach_data* detach_data;
    tCar_crush_flap_data* flap_data;

    user_crush = pActor->user;
    if (user_crush == NULL) {
        return 1;
    }
    model = user_crush->models[0];
    if (model == NULL) {
        return 1;
    }
    crush_data = user_crush->crush_data;
    if (crush_data == NULL) {
        return 1;
    }
    detach_data = crush_data->detach_data;
    if (detach_data == NULL) {
        return 1;
    }
    DRBoundsCopy(pBounds, &model->bounds);
    flap_data = crush_data->flap_data;
    if (flap_data != NULL) {
        BrVector3Copy(pP1, &model->vertices[flap_data->hinge0].p);
        BrVector3Copy(pP2, &model->vertices[flap_data->hinge1].p);
        BrVector3Copy(pP3, &model->vertices[flap_data->hinge2].p);
    } else {
        BrVector3Copy(pP1, &model->vertices[detach_data->field_0x30].p);
        BrVector3Set(pP2, 0.f, 0.f, 0.f);
        BrVector3Set(pP3, 0.f, 0.f, 0.f);
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x0042dab0
// FUNCTION: CARMA2_SW 0x0042db20
// FUNCTION: CARMA2_CHEAT 0x0042dc50
void C2_HOOK_FASTCALL SendSemiDetachBit(tCar_spec* pCar, br_actor* pActor, float pArg3, tNet_game_player_info* pPlayer) {
    tNet_message* message;
    tUser_crush_data* user_crush;
    br_vector3 p1;
    br_vector3 p2;
    br_vector3 p3;
    br_bounds3 bounds;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_semi_detach_bit, player, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_semi_detach_bit, id, 0x8);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_semi_detach_bit, time, 0xc);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_semi_detach_bit, point_1, 0x10);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_semi_detach_bit, point_2, 0x16);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_semi_detach_bit, point_3, 0x1c);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_semi_detach_bit, bounds_min, 0x22);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_semi_detach_bit, bounds_max, 0x28);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_semi_detach_bit, value, 0x2e);
    C2_HOOK_BUG_ON(sizeof(tNet_message_chunk_semi_detach_bit) != 0x30);

    message = NetBuildGuaranteedMessage(eNet_message_chunk_type_semi_detach_bit, 0);
    message->contents.semi_detach_bit.player = NetPlayerFromCar(pCar)->ID;
    user_crush = pActor->user;
    message->contents.semi_detach_bit.id = user_crush->crush_data->id;
    message->contents.semi_detach_bit.time = gPHIL_last_physics_tick + 120;
    if (GetSDBJointPosAndBounds(&p1, &p2, &p3, &bounds, pActor) == 0) {
        CompressVector3(&message->contents.semi_detach_bit.point_1, &p1, -10.0f, 10.0f);
        CompressVector3(&message->contents.semi_detach_bit.point_2, &p2, -10.0f, 10.0f);
        CompressVector3(&message->contents.semi_detach_bit.point_3, &p3, -10.0f, 10.0f);
        CompressVector3(&message->contents.semi_detach_bit.bounds_min, &bounds.min, -10.0f, 10.0f);
        CompressVector3(&message->contents.semi_detach_bit.bounds_max, &bounds.max, -10.0f, 10.0f);
        message->contents.semi_detach_bit.value = DRScalarToU16(pArg3, 0.0f, 40.0f);
        if (pPlayer != NULL) {
            NetGuaranteedSendMessageToPlayer(gCurrent_net_game, message, pPlayer->ID, NULL);
        } else {
            NetGuaranteedSendMessageToEverybody(gCurrent_net_game, message, NULL);
        }
    }
}

// SendDetachBit

// FUNCTION: CARMA2_HW 0x0042da20
// FUNCTION: CARMA2_SW 0x0042da90
// FUNCTION: CARMA2_CHEAT 0x0042dbc0
void C2_HOOK_FASTCALL SendAllSemiDetachedBits(tNet_game_player_info* pPlayer) {
    int i;
    int j;
    tCar_spec* car;
    tCar_crush_spec* crush_spec;

    for (i = 0; i < gNum_active_cars; i++) {
        car = gActive_car_list[i];
        if (car != NULL && car->driver > eDriver_oppo - 1) {
            crush_spec = car->car_crush_spec;
            if (crush_spec != NULL) {
                for (j = 0; j < crush_spec->field_0x270; j++) {
                    SendSemiDetachBit(gActive_car_list[i], crush_spec->field_0x274[j].field_0x0, 0.f, pPlayer);
                }
            }
        }
    }
}

void C2_HOOK_FASTCALL AddNonCar(tNon_car_spec* pNon_car, const tDriver* pDriver) {

    C2_HOOK_BUG_ON(REC2_ASIZE(gActive_non_car_list) != 99);
    // FIXME: pDriver should be passed by argument, not pointer

    if (gNum_active_non_cars == REC2_ASIZE(gActive_non_car_list)) {
#ifdef REC2_CHEAT
        PDEnterDebugger("gActive_non_car_list full up");
    }
    {
#else
    } else {
#endif
        pNon_car->driver = *pDriver;
        gActive_non_car_list[gNum_active_non_cars++] = pNon_car;
        PHILAddActiveObjectImmediately(pNon_car->collision_info, NULL, NULL, NULL);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x00433350
// FUNCTION: CARMA2_SW 0x00433380
// FUNCTION: CARMA2_CHEAT 0x00433520
tPhysics_object* C2_HOOK_FASTCALL DetachBit(tCar_spec* pCar, br_actor* pActor, br_bounds3* pBounds) {
    tUser_crush_data* user_crush;
    tUser_crush_data* parent_user_crush;
    tCar_crush_detach_data* detach_data;
    tNon_car_spec* non_car;
    tPhysics_object* object;
    tCar_bit_spec* bit;
    br_vector3 centre;
    int model_index;

    if (pCar->invulnerable_no_crushage || pCar->car_crush_spec == NULL || pCar->car_crush_spec->field_0x4b8) {
        return NULL;
    }
    user_crush = pActor->user;
    if (user_crush == NULL || user_crush->crush_data == NULL) {
        return NULL;
    }
    detach_data = user_crush->crush_data->detach_data;
    if (detach_data == NULL || detach_data->field_0x28 != 0 || pCar->car_crush_spec->field_0x2b0 == REC2_ASIZE(pCar->car_crush_spec->field_0x2b4)) {
        return NULL;
    }
    non_car = GetNonCar(&gDetached_bit_crush_info_buffer, pActor, pCar);
    if (non_car == NULL) {
        return NULL;
    }
    object = non_car->collision_info;
    parent_user_crush = pActor->parent->user;
    BrVector3Copy(&detach_data->field_0xc, &parent_user_crush->models[0]->vertices[detach_data->min_vertex].p);
    BrVector3Copy(&detach_data->field_0x18, &parent_user_crush->models[0]->vertices[detach_data->max_vertex].p);
    detach_data->field_0x28 = 2;
    bit = &pCar->car_crush_spec->field_0x2b4[pCar->car_crush_spec->field_0x2b0];
    bit->field_0x0 = pActor;
    bit->field_0x4 = pActor->parent;
    bit->field_0x8 = object;
    bit->field_0xc = (undefined4*)detach_data; /* FIXME: field_0xc is a tCar_crush_detach_data* */
    bit->field_0x10 = PDGetTotalTime();
    pCar->car_crush_spec->field_0x2b0 += 1;
    PipeSingleIdentity(pActor);
    PipeSingleRelink(gNon_track_actor, pActor);
    ActorRelink(gNon_track_actor, pActor);
    BrMatrix34Copy(&object->transform_matrix, &pActor->t.t.mat);
    PipeSingleNonCar((tU16)non_car->car_ID, pActor);
    pActor->identifier[3] = '!';
    SetUpDetachedBitObject(object, pActor, user_crush->models[0], detach_data, pCar->car_crush_spec, pBounds, pCar->collision_info);
    object->flags |= 0x100;
    AddNonCar(non_car, &gDetached_bit_crush_info_buffer.driver);
    if (user_crush->groove == NULL) {
        MakeModelMaterialsDoubleSided(user_crush->models[0]);
        PipeSingleDSModel(1, user_crush->models[0]);
    }
    model_index = 0;
    SwitchCarModel(pActor, &model_index);
    if (pBounds != NULL) {
        BrVector3Add(&centre, &pBounds->max, &pBounds->min);
        BrVector3Scale(&centre, &centre, 0.5f);
        CentreModelOnPoint(user_crush->models[0], &centre);
    }
    pCar->use_shell_model = 0;
    if (user_crush->groove != NULL) {
        DisableGroovidelic(pActor, 3);
        PipeSingleGrooveOnOff(0, pActor, 3);
    }
    CompressVector3(&detach_data->field_0x7c, &object->bb1.min, -10.0f, 10.0f);
    CompressVector3(&detach_data->field_0x82, &object->bb1.max, -10.0f, 10.0f);
    return object;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// DoDetaching

// FlapBit

// FlapBits

// StartFlapping

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x0042f3d0
// FUNCTION: CARMA2_SW 0x0042f420
// FUNCTION: CARMA2_CHEAT 0x0042f590
void C2_HOOK_FASTCALL MungeDetachLists(tCar_crush_spec* pCar_crush) {
    int i;
    int new_count;
    tCar_bit_spec* bit;

    new_count = 0;
    for (i = 0; i < pCar_crush->field_0x270; i++) {
        bit = &pCar_crush->field_0x274[i];
        switch (bit->field_0xc[10]) {
        case 1:
            if (new_count != i) {
                pCar_crush->field_0x274[new_count] = *bit;
            }
            new_count++;
            break;
        case 2:
            pCar_crush->field_0x2b4[pCar_crush->field_0x2b0] = *bit;
            pCar_crush->field_0x2b0++;
            break;
        }
    }
    pCar_crush->field_0x270 = new_count;

    new_count = 0;
    for (i = 0; i < pCar_crush->field_0x2b0; i++) {
        switch (pCar_crush->field_0x2b4[i].field_0xc[10]) {
        case 1:
            pCar_crush->field_0x274[pCar_crush->field_0x270] = pCar_crush->field_0x2b4[i];
            pCar_crush->field_0x270++;
            break;
        case 2:
            if (new_count != i) {
                pCar_crush->field_0x2b4[new_count] = pCar_crush->field_0x2b4[i];
            }
            new_count++;
            break;
        }
    }
    pCar_crush->field_0x2b0 = new_count;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x0043b250
// FUNCTION: CARMA2_SW 0x0043b2a0
// FUNCTION: CARMA2_CHEAT 0x0043b480
void C2_HOOK_FASTCALL SendReAttachBit(tCar_spec* pCar, tPhysics_object* pObject) {
    tNet_message* message;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_reattach_bit, player, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_reattach_bit, uid, 0x8);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_reattach_bit, time, 0xc);
    C2_HOOK_BUG_ON(sizeof(tNet_message_chunk_reattach_bit) != 0x10);

    message = NetBuildGuaranteedMessage(eNet_message_chunk_type_reattach_bit, 0);
    message->contents.reattach_bit.player = NetPlayerFromCar(pCar)->ID;
    message->contents.reattach_bit.uid = pObject->uid;
    message->contents.reattach_bit.time = gPHIL_last_physics_tick + 120;
    NetGuaranteedSendMessageToEverybody(gCurrent_net_game, message, NULL);
}

// FUNCTION: CARMA2_HW 0x004387d0
// FUNCTION: CARMA2_SW 0x00438800
// FUNCTION: CARMA2_CHEAT 0x004389e0
void C2_HOOK_FASTCALL StopFlapping(br_actor* pActor, tCar_spec* pCar_spec) {
    tUser_crush_data* user_crush;
    tCar_crush_buffer_entry* crush_data;
    tCar_crush_flap_data* flap_data;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tCar_crush_flap_data, field_0x2, 0x2);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tCar_crush_flap_data, field_0x4, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tCar_crush_flap_data, field_0x6, 0x6);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tCar_crush_flap_data, field_0x8, 0x8);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tCar_crush_flap_data, kev_o_flap, 0x20);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tCar_crush_flap_data, field_0x24, 0x24);

    user_crush = pActor->user;
    if (user_crush != NULL) {
        crush_data = user_crush->crush_data;
        if (crush_data != NULL) {
            flap_data = crush_data->flap_data;
            if (flap_data != NULL) {
                if (flap_data->kev_o_flap) {
                    if (gNet_mode != eNet_mode_none) {
                        if (gNet_mode == eNet_mode_host) {
                            SendReAttachBit(pCar_spec, flap_data->field_0x24);
                        }
                    } else {
                        ReAttachBit(pCar_spec, pCar_spec->car_model_actor, pActor, flap_data->field_0x24);
                        MungeDetachLists(pCar_spec->car_crush_spec);
                    }
                } else {
                    pCar_spec->car_crush_spec->field_0x134--;
                    BrMatrix34Identity(&pActor->t.t.mat);
                    PipeSingleFlap(pActor, -flap_data->field_0x4);
                    flap_data->field_0x4 = 0;
                    flap_data->field_0x2 = 0;
                    flap_data->field_0x6 = BR_ANGLE_DEG(90);
                    flap_data->field_0x8 = BR_ANGLE_DEG(90);
                    flap_data->field_0x0 = 0;
                }
                DRS3StartSound3D(gCar_outlet, eSoundId_DoorSlam,
                    &pCar_spec->car_master_actor->t.t.translate.t, &gZero_v__car,
                    1, 255, IRandomBetween(S3_FIXED_INT(0.875f), S3_FIXED_INT(1.125f)), S3_FIXED_INT(1));
            }
        }
    }
}

// DoFlapping

// FUNCTION: CARMA2_HW 0x0042ddc0
// FUNCTION: CARMA2_SW 0x0042de30
// FUNCTION: CARMA2_CHEAT 0x0042df60
intptr_t C2_HOOK_CDECL ToggleFlapsCB2(br_actor* pActor, void* pCar) {
    tUser_crush_data* user_crush;
    tCar_crush_buffer_entry* crush_data;
    tCar_crush_flap_data* flap_data;

    user_crush = pActor->user;
    if (user_crush != NULL) {
        crush_data = user_crush->crush_data;
        if (crush_data != NULL) {
            flap_data = crush_data->flap_data;
            if (flap_data != NULL && flap_data->kev_o_flap != 0) {
                if (flap_data->field_0x0 != 0) {
                    SetFlappage(pActor, pCar, 0, 0.f);
                } else {
                    SetFlappage(pActor, pCar, 0x1, 20.f);
                }
            }
        }
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x0042ddb0
// FUNCTION: CARMA2_SW 0x0042de20
// FUNCTION: CARMA2_CHEAT 0x0042df50
int C2_HOOK_FASTCALL ToggleFlapsCB(tPhysics_object* pCollision_info, void* pCar) {
    DRActorEnumRecurse(pCollision_info->actor, ToggleFlapsCB2, pCar);
    return 0;
}

void C2_HOOK_FASTCALL SendToggleFlaps(tCar_spec* pCar) {
    tNet_message_chunk* chunk;
    tNet_game_player_info* player;

    chunk = NetGetToHostContents(eNet_message_chunk_type_toggle_doors, 0);
    player = NetPlayerFromCar(pCar);
    if (player != NULL) {
        chunk->toggle_doors.id = player->ID;
    }
}

// FUNCTION: CARMA2_HW 0x0042dd50
// FUNCTION: CARMA2_SW 0x0042ddc0
// FUNCTION: CARMA2_CHEAT 0x0042def0
void C2_HOOK_FASTCALL ToggleFlaps(void) {

    if (gCountdown || gToo_poor_for_recovery_timeout) {
        return;
    }
    if (gNet_mode == eNet_mode_none || gNet_mode == eNet_mode_host) {
        PhysicsObjectRecurse(gProgram_state.current_car.collision_info, ToggleFlapsCB, &gProgram_state.current_car);
    } else {
        SendToggleFlaps(&gProgram_state.current_car);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x00434910
// FUNCTION: CARMA2_SW 0x00434940
// FUNCTION: CARMA2_CHEAT 0x00434b00
int C2_HOOK_FASTCALL BitObjectIsSufficientlyOutsideCarObjectToDetach(tPhysics_object* pObject) {
    br_vector3 world_direction;
    br_vector3 parent_direction;
    const br_vector3* limit_direction;
    br_scalar alignment;
    int i;

    for (i = 0; i < pObject->physics_joint1->count_limits; i++) {
        BrMatrix34ApplyV(&world_direction, &pObject->physics_joint1->limits[i].child, &pObject->actor->t.t.mat);
        BrMatrix34TApplyV(&parent_direction, &world_direction, &pObject->parent->actor->t.t.mat);
        limit_direction = &pObject->physics_joint1->limits[i].parent;
        alignment = BrVector3Dot(limit_direction, &parent_direction);
        if (alignment > 0.707107f) {
            return 1;
        }
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x0042f4e0
// FUNCTION: CARMA2_SW 0x0042f530
// FUNCTION: CARMA2_CHEAT 0x0042f6a0
void C2_HOOK_FASTCALL FullyDetachBit(tCar_spec* pCar, tPhysics_object* pObject) {
    br_actor* actor;
    tUser_crush_data* user_crush;
    tCar_crush_detach_data* detach_data;
    tNon_car_spec* non_car;

    actor = pObject->actor;
    if (actor != NULL && (user_crush = actor->user) != NULL && user_crush->crush_data != NULL
            && (detach_data = user_crush->crush_data->detach_data) != NULL && detach_data->field_0x28 == 1) {
        PhysicsRemoveObject(pObject);
        if (pObject->physics_joint1 != NULL) {
            pObject->physics_joint1->type = eJoint_none;
            pObject->physics_joint1 = NULL;
        }
        if (gPHIL_doing_physics) {
            TellPhysicsJointsHaveChanged(pCar->collision_info);
        }
        pObject->flags |= 0x100;
        non_car = actor->type_data;
        AddNonCar(non_car, &gDetached_bit_crush_info_buffer.driver);
        PipeSingleNonCar((tU16)non_car->car_ID, actor);
        actor->identifier[3] = '!';
        detach_data->field_0x28 = 2;
        pCar->use_shell_model = 0;
    }
}

// FUNCTION: CARMA2_HW 0x004314b0
// FUNCTION: CARMA2_SW 0x004314e0
// FUNCTION: CARMA2_CHEAT 0x00431680
void C2_HOOK_FASTCALL SendFullyDetachBit(tCar_spec* pCar, tPhysics_object* pObject) {
    tNet_message* message;
    br_vector3 p1;
    br_vector3 p2;
    br_vector3 p3;
    br_bounds3 bounds;

    message = NetBuildGuaranteedMessage(eNet_message_chunk_type_fully_detach_bit, 0);
    message->contents.fully_detach_bit.player = NetPlayerFromCar(pCar)->ID;
    message->contents.fully_detach_bit.id = pObject->uid;
    message->contents.fully_detach_bit.time = gPHIL_last_physics_tick + 120;
    if (GetSDBJointPosAndBounds(&p1, &p2, &p3, &bounds, pObject->actor) == 0) {
        CompressVector3(&message->contents.fully_detach_bit.point_1, &p1, -10.0f, 10.0f);
        CompressVector3(&message->contents.fully_detach_bit.point_2, &p2, -10.0f, 10.0f);
        CompressVector3(&message->contents.fully_detach_bit.point_3, &p3, -10.0f, 10.0f);
        CompressVector3(&message->contents.fully_detach_bit.bounds_min, &bounds.min, -10.0f, 10.0f);
        CompressVector3(&message->contents.fully_detach_bit.bounds_max, &bounds.max, -10.0f, 10.0f);
        NetGuaranteedSendMessageToEverybody(gCurrent_net_game, message, NULL);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x00438900
// FUNCTION: CARMA2_SW 0x00438930
// FUNCTION: CARMA2_CHEAT 0x00438b10
void C2_HOOK_FASTCALL DoFullyDetaching(void) {
    int i;
    int j;
    int k;
    int detach;
    int found;
    int elapsed;
    tCar_spec* car;
    tCar_crush_spec* car_crush;
    tCar_bit_spec* bit;

    if (gNet_mode != eNet_mode_none && gNet_mode != eNet_mode_host) {
        return;
    }
    for (i = 0; i < gNum_active_cars; i++) {
        car = gActive_car_list[i];
        if (car == NULL || car->driver <= eDriver_oppo - 1) {
            continue;
        }
        car_crush = car->car_crush_spec;
        if (car_crush == NULL) {
            continue;
        }
        for (j = 0; j < car_crush->field_0x270; j++) {
            bit = &car_crush->field_0x274[j];
            switch (bit->field_0xc[9]) {
            case 2:
            case 4:
                detach = 1;
                break;
            case 0:
            case 1:
                detach = BitObjectIsSufficientlyOutsideCarObjectToDetach(bit->field_0x8);
                elapsed = PDGetTotalTime() - bit->field_0x10;
                if ((float)elapsed < gMax_detach_time_ms) {
                    detach &= PercentageChance((int)((float)(elapsed * 100) / gMax_detach_time_ms));
                }
                break;
            default:
                detach = 0;
                break;
            }
            if (detach) {
                if (gNet_mode != eNet_mode_none) {
                    found = 0;
                    for (k = 0; k < gCount_net_crush_full_detach_bit_list; k++) {
                        if (gNet_crush_full_detach_bit_list[k].object == bit->field_0x8) {
                            found = 1;
                            break;
                        }
                    }
                    if (!found) {
                        SendFullyDetachBit(gActive_car_list[i], bit->field_0x8);
                    }
                } else {
                    FullyDetachBit(gActive_car_list[i], bit->field_0x8);
                }
            }
        }
        MungeDetachLists(car_crush);
    }
}

inline void C2_HOOK_FASTCALL CalculateCollisionObjectStuffForSplitHalves(br_scalar pSplit_pos, const tCar_vital_bits* pVital_bits, tPhysics_object* pObject1, tPhysics_object* pObject2, int pAxis, int pSwap) {
    br_scalar below;
    br_scalar above;
    br_scalar cm_offset;
    br_scalar cm_below;
    br_scalar mass_term;
    br_scalar mass1;
    br_scalar mass2;
    br_scalar pos_below;
    br_scalar pos_above;
    br_scalar d1;
    br_scalar d2;
    br_scalar inertia;
    br_vector3 I;
    br_vector3 tv;
    int axis1;
    int axis2;

    below = pSplit_pos - pVital_bits->bb1.min.v[pAxis];
    above = pVital_bits->bb1.max.v[pAxis] - pSplit_pos;
    cm_offset = pVital_bits->cmpos.v[pAxis] - pVital_bits->bb1.min.v[pAxis];
    BrVector3Copy(&pObject1->cmpos, &pVital_bits->cmpos);
    cm_below = cm_offset * below / (below + above);
    BrVector3Copy(&pObject2->cmpos, &pVital_bits->cmpos);
    mass_term = below * (below - cm_below);
    pos_below = cm_below + pVital_bits->bb1.min.v[pAxis];
    pos_above = below + cm_offset * above / (below + above) + pVital_bits->bb1.min.v[pAxis];
    mass2 = pVital_bits->M * mass_term / (above * cm_below + mass_term);
    mass1 = pVital_bits->M - mass2;
    if (pos_below > pSplit_pos - 0.1f / WORLD_SCALE) {
        pos_below = pSplit_pos - 0.1f / WORLD_SCALE;
    }
    if (pos_above < pSplit_pos + 0.1f / WORLD_SCALE) {
        pos_above = pSplit_pos + 0.1f / WORLD_SCALE;
    }
    if (!pSwap) {
        pObject1->M = mass1;
        pObject2->M = mass2;
        pObject1->cmpos.v[pAxis] = pos_above;
        pObject2->cmpos.v[pAxis] = pos_below;
    } else {
        pObject1->M = mass2;
        pObject2->M = mass1;
        pObject1->cmpos.v[pAxis] = pos_below;
        pObject2->cmpos.v[pAxis] = pos_above;
    }
    BrVector3Copy(&pObject1->omega, &pVital_bits->omega);
    BrVector3Copy(&pObject2->omega, &pVital_bits->omega);

    BrVector3Sub(&tv, &pObject1->cmpos, &pVital_bits->cmpos);
    BrVector3Cross(&pObject1->v, &pVital_bits->omega, &tv);
    BrMatrix34ApplyV(&tv, &pObject1->v, &pVital_bits->actor->t.t.mat);
    BrVector3Add(&pObject1->v, &tv, &pVital_bits->v);
    BrMatrix34TApplyV(&pObject1->velocity_car_space, &pObject1->v, &pObject1->actor->t.t.mat);

    BrVector3Sub(&tv, &pObject2->cmpos, &pVital_bits->cmpos);
    BrVector3Cross(&pObject2->v, &pVital_bits->omega, &tv);
    BrMatrix34ApplyV(&tv, &pObject2->v, &pVital_bits->actor->t.t.mat);
    BrVector3Add(&pObject2->v, &tv, &pVital_bits->v);
    BrMatrix34TApplyV(&pObject2->velocity_car_space, &pObject2->v, &pObject2->actor->t.t.mat);

    pObject1->I.v[pAxis] = pVital_bits->I.v[pAxis] * pObject1->M / pVital_bits->M;
    axis1 = (pAxis + 1) % 3;
    axis2 = (pAxis + 2) % 3;
    pObject2->I.v[pAxis] = pVital_bits->I.v[pAxis] * pObject2->M / pVital_bits->M;
    d2 = pObject2->cmpos.v[pAxis] - pVital_bits->cmpos.v[pAxis];
    d1 = pObject1->cmpos.v[pAxis] - pVital_bits->cmpos.v[pAxis];
    inertia = pObject1->M * d1 * d1 + pObject2->M * d2 * d2;
    I.v[axis1] = pVital_bits->I.v[axis1] - inertia;
    pObject1->I.v[axis1] = pObject1->M * I.v[axis1] / pVital_bits->M;
    pObject2->I.v[axis1] = pObject2->M * I.v[axis1] / pVital_bits->M;
    I.v[axis2] = pVital_bits->I.v[axis2] - inertia;
    pObject1->I.v[axis2] = pObject1->M * I.v[axis2] / pVital_bits->M;
    pObject2->I.v[axis2] = pObject2->M * I.v[axis2] / pVital_bits->M;
    pObject1->field_0xed = 1;
    pObject2->field_0xed = 1;
    pObject1->disable_move_rotate = 0;
    pObject2->disable_move_rotate = 0;
}

inline void C2_HOOK_FASTCALL SetUpCollisionInfoStuffForSplitHalf(tNon_car_spec* pNon_car, const tCar_spec* pCar) {

    BrMatrix34Copy(&pNon_car->collision_info->transform_matrix, &pCar->collision_info->transform_matrix);
    pNon_car->collision_info->last_special_volume = pCar->collision_info->last_special_volume;
    pNon_car->collision_info->auto_special_volume = pCar->collision_info->auto_special_volume;
    BrVector3Copy(&pNon_car->collision_info->water_normal, &pCar->collision_info->water_normal);
    pNon_car->collision_info->water_d = pCar->collision_info->water_d;
    pNon_car->collision_info->water_depth_factor = pCar->collision_info->water_depth_factor;
}

inline void C2_HOOK_FASTCALL SetFace(br_face* pFace, tU16 pVertex1, tU16 pVertex2, tU16 pVertex3) {

    pFace->vertices[0] = pVertex1;
    pFace->vertices[1] = pVertex2;
    pFace->vertices[2] = pVertex3;
    pFace->material = gDAT_0067be70->material;
    pFace->smoothing = gDAT_0067be70->smoothing;
}

inline int C2_HOOK_FASTCALL AddSplitVertexIndex(tU16 pVertex1, tU16 pVertex2, tU16 pSplit_vertex1, tU16 pSplit_vertex2) {
    tSplit_vertex* split;

    for (split = gSplit_vertices_0067a3b0; split->split_vertex1 != 0; split++) {
        if (split->vertex1 == pVertex1 && split->vertex2 == pVertex2) {
            return 0;
        }
    }
    split->vertex1 = pVertex1;
    split->vertex2 = pVertex2;
    split->split_vertex1 = pSplit_vertex1;
    split->split_vertex2 = pSplit_vertex2;
    split->needs_update = 1;
    return 1;
}

// CreateSplitVertex

// FUNCTION: CARMA2_HW 0x00430150
// FUNCTION: CARMA2_SW 0x00430180
// FUNCTION: CARMA2_CHEAT 0x00430320
void C2_HOOK_FASTCALL GetSplitVertex(tU16 pVertex1, tU16 pVertex2, tU16* pSplit_vertex1, tU16* pSplit_vertex2, const float* pDistances) {
    tSplit_vertex* split;
    br_vertex* v;
    float t;
    float s;

    for (split = gSplit_vertices_0067a3b0; split->split_vertex1 != 0; split++) {
        if (split->vertex1 == pVertex1 && split->vertex2 == pVertex2) {
            *pSplit_vertex1 = split->split_vertex1;
            *pSplit_vertex2 = split->split_vertex2;
            if (split->needs_update) {
                v = &gDAT_006796c0[*pSplit_vertex1];
                t = (float)fabs((pDistances[pVertex2] + SRandomBetween(-0.028985508f, 0.028985508f)) / (pDistances[pVertex1] - pDistances[pVertex2]));
                if (t <= 0.0f) {
                    t = 0.0001f;
                } else if (t >= 1.0f) {
                    t = 0.9999f;
                }
                s = 1.0f - t;
                v->p.v[0] = gDAT_00679444[pVertex2].p.v[0] * s + gDAT_00679444[pVertex1].p.v[0] * t;
                v->p.v[1] = gDAT_00679444[pVertex2].p.v[1] * s + gDAT_00679444[pVertex1].p.v[1] * t;
                v->p.v[2] = gDAT_00679444[pVertex2].p.v[2] * s + gDAT_00679444[pVertex1].p.v[2] * t;
                v->map.v[0] = gDAT_00679444[pVertex2].map.v[0] * s + gDAT_00679444[pVertex1].map.v[0] * t;
                v->map.v[1] = gDAT_00679444[pVertex2].map.v[1] * s + gDAT_00679444[pVertex1].map.v[1] * t;
                BrVector3Copy(&gDAT_006796c4[*pSplit_vertex2].p, &gDAT_006796c0[*pSplit_vertex1].p);
                gDAT_006796c4[*pSplit_vertex2].map.v[0] = gDAT_006796c0[*pSplit_vertex1].map.v[0];
                gDAT_006796c4[*pSplit_vertex2].map.v[1] = gDAT_006796c0[*pSplit_vertex1].map.v[1];
                split->needs_update = 0;
            }
            return;
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x0042f5d0
// FUNCTION: CARMA2_SW 0x0042f620
// FUNCTION: CARMA2_CHEAT 0x0042f7a0
void C2_HOOK_FASTCALL SplitModel(br_model* pModel, br_model** pModel_1, br_model** pModel_2, const br_vector4* pPlane, int pFlags) {
    tU16 count_faces_1;
    tU16 nfaces;
    tU16 split_01_0;
    tU16 count_vertices_2;
    tU16 count_vertices_1;
    tU16 split_12_1;
    br_face* face_1;
    tU16 n0;
    tU16 split_12_2;
    tU16 split_02_0;
    br_vertex* vertex_2;
    tU16 split_02_2;
    br_face* face_2;
    tU16 n2;
    tU8 sides[1024];
    tU16 i;
    tU16 v0;
    tU16 split_01_1;
    tU16 v2;
    br_vertex* vertex;
    tS8 face_types[1024];
    tU16 v1;
    tU16 vertex_indices[1024];
    br_scalar distances[1024];
    tU16 n1;
    br_vertex* vertex_1;
    tU16 nvertices;
    tU16 count_faces_2;

    if (pModel->nvertices > 1024) {
        PDFatalError("By the death spanners of Mars, there's a lot of vertices on that model.");
    }
    nfaces = pModel->nfaces;
    nvertices = pModel->nvertices;
    count_vertices_1 = 0;
    count_vertices_2 = 0;
    gDAT_00679444 = pModel->vertices;
    vertex = pModel->vertices;
    for (i = 0; i < nvertices; i++, vertex++) {
        distances[i] = BrVector3Dot(&vertex->p, (const br_vector3*)pPlane) - pPlane->v[3];
        if (distances[i] > 0.0f) {
            sides[i] = 0;
            count_vertices_1++;
        } else {
            sides[i] = 1;
            count_vertices_2++;
        }
    }
    for (i = 0; i < REC2_ASIZE(gSplit_vertices_0067a3b0); i++) {
        gSplit_vertices_0067a3b0[i].split_vertex1 = 0;
    }
    count_faces_1 = 0;
    count_faces_2 = 0;
    gDAT_0067be70 = pModel->faces;
    for (i = 0; i < nfaces; i++) {
        v0 = gDAT_0067be70->vertices[0];
        v1 = gDAT_0067be70->vertices[1];
        v2 = gDAT_0067be70->vertices[2];
        face_types[i] = sides[v0] | (sides[v1] << 1) | (sides[v2] << 2);
        switch (face_types[i]) {
        case 0:
            count_faces_1++;
            break;
        case 1:
            if (AddSplitVertexIndex(v1, v0, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            if (AddSplitVertexIndex(v2, v0, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            count_faces_1 += 2;
            count_faces_2++;
            break;
        case 2:
            if (AddSplitVertexIndex(v0, v1, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            if (AddSplitVertexIndex(v2, v1, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            count_faces_1 += 2;
            count_faces_2++;
            break;
        case 3:
            if (AddSplitVertexIndex(v2, v0, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            if (AddSplitVertexIndex(v2, v1, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            count_faces_1++;
            count_faces_2 += 2;
            break;
        case 4:
            if (AddSplitVertexIndex(v0, v2, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            if (AddSplitVertexIndex(v1, v2, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            count_faces_1 += 2;
            count_faces_2++;
            break;
        case 5:
            if (AddSplitVertexIndex(v1, v0, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            if (AddSplitVertexIndex(v1, v2, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            count_faces_1++;
            count_faces_2 += 2;
            break;
        case 6:
            if (AddSplitVertexIndex(v0, v1, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            if (AddSplitVertexIndex(v0, v2, count_vertices_1, count_vertices_2)) {
                count_vertices_1++;
                count_vertices_2++;
            }
            count_faces_1++;
            count_faces_2 += 2;
            break;
        case 7:
            count_faces_2++;
            break;
        }
        gDAT_0067be70++;
    }
    *pModel_1 = BrModelAllocate(pModel->identifier, count_vertices_1, count_faces_1);
    *pModel_2 = BrModelAllocate(pModel->identifier, count_vertices_2, count_faces_2);
    (*pModel_1)->flags |= BR_MODF_UPDATEABLE | BR_MODF_FACES_ONLY;
    (*pModel_2)->flags |= BR_MODF_UPDATEABLE | BR_MODF_FACES_ONLY;
    count_vertices_1 = 0;
    count_vertices_2 = 0;
    gDAT_006796c0 = (*pModel_1)->vertices;
    vertex_1 = gDAT_006796c0;
    gDAT_006796c4 = (*pModel_2)->vertices;
    vertex_2 = gDAT_006796c4;
    vertex = pModel->vertices;
    for (i = 0; i < nvertices; i++, vertex++) {
        if (sides[i] != 0) {
            BrVector3Copy(&vertex_2->p, &vertex->p);
            BrVector2Copy(&vertex_2->map, &vertex->map);
            vertex_indices[i] = count_vertices_2;
            count_vertices_2++;
            vertex_2++;
        } else {
            BrVector3Copy(&vertex_1->p, &vertex->p);
            BrVector2Copy(&vertex_1->map, &vertex->map);
            vertex_indices[i] = count_vertices_1;
            count_vertices_1++;
            vertex_1++;
        }
    }
    face_1 = (*pModel_1)->faces;
    face_2 = (*pModel_2)->faces;
    gDAT_0067be70 = pModel->faces;
    for (i = 0; i < nfaces; i++) {
        v0 = gDAT_0067be70->vertices[0];
        v1 = gDAT_0067be70->vertices[1];
        v2 = gDAT_0067be70->vertices[2];
        n0 = vertex_indices[v0];
        n1 = vertex_indices[v1];
        n2 = vertex_indices[v2];
        switch (face_types[i]) {
        case 0:
            SetFace(face_1++, n0, n1, n2);
            break;
        case 1:
            GetSplitVertex(v1, v0, &split_01_1, &split_01_0, distances);
            GetSplitVertex(v2, v0, &split_02_2, &split_02_0, distances);
            SetFace(face_2++, n0, split_01_0, split_02_0);
            SetFace(face_1++, n1, n2, split_01_1);
            SetFace(face_1++, n2, split_02_2, split_01_1);
            break;
        case 2:
            GetSplitVertex(v0, v1, &split_01_0, &split_01_1, distances);
            GetSplitVertex(v2, v1, &split_12_2, &split_12_1, distances);
            SetFace(face_1++, n0, split_01_0, split_12_2);
            SetFace(face_2++, n1, split_12_1, split_01_1);
            SetFace(face_1++, n2, n0, split_12_2);
            break;
        case 3:
            GetSplitVertex(v2, v0, &split_02_2, &split_02_0, distances);
            GetSplitVertex(v2, v1, &split_12_2, &split_12_1, distances);
            SetFace(face_2++, n0, split_12_1, split_02_0);
            SetFace(face_2++, n1, split_12_1, n0);
            SetFace(face_1++, n2, split_02_2, split_12_2);
            break;
        case 4:
            GetSplitVertex(v0, v2, &split_02_0, &split_02_2, distances);
            GetSplitVertex(v1, v2, &split_12_1, &split_12_2, distances);
            SetFace(face_1++, n0, split_12_1, split_02_0);
            SetFace(face_1++, n1, split_12_1, n0);
            SetFace(face_2++, n2, split_02_2, split_12_2);
            break;
        case 5:
            GetSplitVertex(v1, v0, &split_01_1, &split_01_0, distances);
            GetSplitVertex(v1, v2, &split_12_1, &split_12_2, distances);
            SetFace(face_2++, n0, split_01_0, split_12_2);
            SetFace(face_1++, n1, split_12_1, split_01_1);
            SetFace(face_2++, n2, n0, split_12_2);
            break;
        case 6:
            GetSplitVertex(v0, v1, &split_01_0, &split_01_1, distances);
            GetSplitVertex(v0, v2, &split_02_0, &split_02_2, distances);
            SetFace(face_1++, n0, split_01_0, split_02_0);
            SetFace(face_2++, n1, n2, split_01_1);
            SetFace(face_2++, n2, split_02_2, split_01_1);
            break;
        case 7:
            SetFace(face_2++, n0, n1, n2);
            break;
        }
        gDAT_0067be70++;
    }
#ifdef REC2_HW
    WhitenVertexRGB(pModel_1, 1);
#endif
    BrModelAdd(*pModel_1);
    if (pFlags != 0) {
        BrModelFree(*pModel_2);
    } else {
#ifdef REC2_HW
        WhitenVertexRGB(pModel_2, 1);
#endif
        BrModelAdd(*pModel_2);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x00430600
// FUNCTION: CARMA2_SW 0x00430630
// FUNCTION: CARMA2_CHEAT 0x004307d0
void C2_HOOK_FASTCALL CreateSplitPoints(br_vector3* pDest1, br_vector3* pDest2, const br_vector3* pV1, const br_vector3* pV2, float pMin, float pMax) {
    float t;
    br_vector3 a;
    br_vector3 b;

    t = -((pMin - 0.007246377f) / (pMax - pMin));
    BrVector3Scale(&a, pV1, 1.0f - t);
    BrVector3Scale(&b, pV2, t);
    BrVector3Add(pDest1, &a, &b);
    t = -((pMin + 0.007246377f) / (pMax - pMin));
    BrVector3Scale(&a, pV1, 1.0f - t);
    BrVector3Scale(&b, pV2, t);
    BrVector3Add(pDest2, &a, &b);

}

// FUNCTION: CARMA2_HW 0x004303c0
// FUNCTION: CARMA2_SW 0x004303f0
// FUNCTION: CARMA2_CHEAT 0x00430590
void C2_HOOK_FASTCALL SplitCollisionShape(tPhysics_shape* pShape, tCollision_shape_polyhedron* pPositive, tCollision_shape_polyhedron* pNegative, const br_vector4* pPlane) {
    br_vector3* positive;
    br_vector3* negative;
    int count_positive;
    int count_negative;
    int i;
    int a;
    int b;
    float distances[16];
    int sides[16];

    if (pShape->common.type != kCollisionShapeType_Polyhedron) {
        PDFatalError("Oooh no. I can't split that sort of shape, Mrs Jabberwok.");
    }
    positive = pPositive->polyhedron.points;
    negative = pNegative->polyhedron.points;
    count_positive = 0;
    count_negative = 0;
    for (i = 0; i < pShape->polyhedron.polyhedron.count_points && i < (int)REC2_ASIZE(distances); i++) {
        distances[i] = BrVector3Dot(&pShape->polyhedron.polyhedron.points[i], pPlane) - pPlane->v[3];
        if (distances[i] <= 0.0f) {
            BrVector3Copy(negative, &pShape->polyhedron.polyhedron.points[i]);
            negative++;
            count_negative++;
            sides[i] = 2;
        } else {
            BrVector3Copy(positive, &pShape->polyhedron.polyhedron.points[i]);
            count_positive++;
            sides[i] = 1;
            positive++;
        }
    }
    for (i = 0; i < pShape->polyhedron.polyhedron.count_edges; i++) {
        if (count_positive > 15 || count_negative > 15) {
            break;
        }
        a = pShape->polyhedron.polyhedron.edges[i].index1;
        b = pShape->polyhedron.polyhedron.edges[i].index2;
        if (sides[a] != sides[b]) {
            if (sides[a] == 1) {
                CreateSplitPoints(positive, negative, &pShape->polyhedron.polyhedron.points[a], &pShape->polyhedron.polyhedron.points[b], distances[a], distances[b]);
            } else {
                CreateSplitPoints(positive, negative, &pShape->polyhedron.polyhedron.points[b], &pShape->polyhedron.polyhedron.points[a], distances[b], distances[a]);
            }
            positive++;
            negative++;
            count_positive++;
            count_negative++;
        }
    }
    pPositive->polyhedron.count_points = count_positive;
    pNegative->polyhedron.count_points = count_negative;
    if (count_positive < 4) {
        pPositive->polyhedron.count_points = 0;
        pPositive->polyhedron.count_edges = 0;
        pPositive->polyhedron.count_planes = 0;
    } else {
        FillInShape((tPhysics_shape*)pPositive);
    }
    if (count_negative < 4) {
        pNegative->polyhedron.count_points = 0;
        pNegative->polyhedron.count_edges = 0;
        pNegative->polyhedron.count_planes = 0;
    } else {
        FillInShape((tPhysics_shape*)pNegative);
    }
}

inline void C2_HOOK_FASTCALL SplitCarCollisionShapes(tCar_spec* pCar, tPhysics_object* pNon_car_object, const tSplit_info* pSplit_info) {
    tCar_crush_spec* crush_spec;
    tPhysics_shape* shape;
    tPhysics_shape* last_shape;
    tPhysics_shape* next;
    int i;

    last_shape = NULL;
    crush_spec = pCar->car_crush_spec;
    shape = pNon_car_object->shape;
    for (i = 0; i < crush_spec->count_shapes; i++) {
        if (!crush_spec->field_0x4[i].field_0x8) {
            /* FIXME: SplitCollisionShape takes the plane as a br_vector4 */
            SplitCollisionShape((tPhysics_shape*)crush_spec->field_0x4[i].field_0x0, crush_spec->field_0x4[i].field_0x4, &shape->polyhedron, (const br_vector4*)pSplit_info);
            shape = shape->common.next;
            if (last_shape != NULL) {
                last_shape->common.next = (tPhysics_shape*)crush_spec->field_0x4[i].field_0x4;
            } else {
                pCar->collision_info->shape = (tPhysics_shape*)crush_spec->field_0x4[i].field_0x4;
            }
            last_shape = (tPhysics_shape*)crush_spec->field_0x4[i].field_0x4;
        }
    }
    if (last_shape != NULL) {
        last_shape->common.next = NULL;
    }
    for (; i < 4; i++) {
        shape->polyhedron.polyhedron.count_points = 0;
        shape->polyhedron.polyhedron.count_edges = 0;
        shape->polyhedron.polyhedron.count_planes = 0;
        shape = shape->common.next;
    }
    for (i = 0; i < (int)REC2_ASIZE(crush_spec->field_0x564); i++) {
        if (BrVector3Dot(&crush_spec->field_0x564[i]->wireframe.points[0], &pSplit_info->normal) - pSplit_info->d <= 0.0f) {
            next = pNon_car_object->shape;
            pNon_car_object->shape = (tPhysics_shape*)crush_spec->field_0x564[i];
            crush_spec->field_0x564[i]->common.next = next;
        } else {
            next = pCar->collision_info->shape;
            pCar->collision_info->shape = (tPhysics_shape*)crush_spec->field_0x564[i];
            crush_spec->field_0x564[i]->common.next = next;
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x00430d80
// FUNCTION: CARMA2_SW 0x00430db0
// FUNCTION: CARMA2_CHEAT 0x00430f50
int C2_HOOK_FASTCALL QuantizeWithinBounds(br_scalar pQuant, br_scalar pMin, br_scalar pMax, br_scalar* pValue) {
    br_scalar range;
    br_scalar rounded;
    tS32 count;
    tS32 index;

    range = pMax - pMin;
    rounded = range / pQuant;
    if (rounded > 0.0f) {
        rounded += 0.5f;
    } else {
        rounded -= 0.5f;
    }
    count = (tS32)rounded;
    if (count == 0) {
        count = 1;
    }
    pQuant = range / (br_scalar)count;
    rounded = (*pValue - pMin) / pQuant;
    if (rounded > 0.0f) {
        rounded += 0.5f;
    } else {
        rounded -= 0.5f;
    }
    index = (tS32)rounded;
    if (index < 0 || index > count) {
        return 0;
    }
    *pValue = (br_scalar)index * pQuant + pMin;
    return 1;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

inline void C2_HOOK_FASTCALL SaveVitalBitsOfObject(tCar_vital_bits* pVital_bits, const tPhysics_object* pObject, const tCar_spec* pCar) {

    pVital_bits->actor = pObject->actor;
    pVital_bits->M = pObject->M / pCar->field_0x4c8;
    pVital_bits->I.v[0] = pObject->I.v[0] / pCar->field_0x4c8;
    pVital_bits->I.v[1] = pObject->I.v[1] / pCar->field_0x4c8;
    pVital_bits->I.v[2] = pObject->I.v[2] / pCar->field_0x4c8;
    BrVector3Copy(&pVital_bits->cmpos, &pObject->cmpos);
    DRBoundsCopy(&pVital_bits->bb1, &pObject->bb1);
    DRBoundsCopy(&pVital_bits->bb2, &pObject->bb2);
    BrVector3Copy(&pVital_bits->field_0x50, &pObject->field_0x54);
    BrVector3Copy(&pVital_bits->v, &pObject->v);
    BrVector3Copy(&pVital_bits->omega, &pObject->omega);
}

// FUNCTION: CARMA2_HW 0x00430730
// FUNCTION: CARMA2_SW 0x00430760
// FUNCTION: CARMA2_CHEAT 0x00430900
intptr_t C2_HOOK_CDECL MakeCarModelsMaterialsDoubleSided(br_actor* pActor, void* pArg) {
    tUser_crush_data* user_crush = pActor->user;
    tCar_spec* car_spec = pArg;
    int i;

    if (user_crush != NULL) {
        for (i = 0; i < car_spec->count_detail_levels; i++) {
            if (user_crush->models[i] != NULL) {
                MakeModelMaterialsDoubleSided(user_crush->models[i]);
            }
        }
    }
    return 0;
}

inline void C2_HOOK_FASTCALL SwapCarShapes(tCar_spec* pCar, tPhysics_shape* pShape) {

    pCar->collision_info->shape = pShape;
    UpdateCollisionObject(pCar->collision_info);
    pCar->collision_info->bb2.min.v[1] = GetCarOverallBoundsMinY(pCar);
}

inline int C2_HOOK_FASTCALL IsAWheelOrPivotActor(br_actor* pActor, tCar_spec* pCar) {
    int i;

    for (i = 0; i < (int)REC2_ASIZE(pCar->wheel_actors); i++) {
        if (pActor == pCar->pivot_actors[i] || pActor == pCar->wheel_actors[i]) {
            return 1;
        }
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x0042deb0
// FUNCTION: CARMA2_SW 0x0042df20
// FUNCTION: CARMA2_CHEAT 0x0042e050
intptr_t C2_HOOK_CDECL MakeCarModelsMaterialsSingleSided(br_actor* pActor, void* pArg) {
    tUser_crush_data* user_crush = pActor->user;
    tCar_spec* car_spec = pArg;
    int i;

    if (user_crush != NULL) {
        for (i = 0; i < car_spec->count_detail_levels; i++) {
            if (user_crush->models[i] != NULL) {
                MakeModelMaterialsSingleSided(user_crush->models[i]);
            }
        }
    }
    return 0;
}

// IsOnNonCarHalf

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x0042e2e0
// FUNCTION: CARMA2_SW 0x0042e350
// FUNCTION: CARMA2_CHEAT 0x0042e480
void C2_HOOK_FASTCALL SplitCar(tCar_spec* pCar, const tSplit_info* pSplit_info, int pArg3) {
    tCar_crush_spec* crush_spec;
    br_bounds3* bounds;
    tUser_crush_data* user_crush;
    tUser_crush_data* child_user;
    tNon_car_spec* non_car;
    tPhysics_object* object;
    tPhysics_object* next_object;
    br_actor* non_car_actor;
    br_actor* model_actor;
    br_actor* child;
    br_actor* next_child;
    br_model** split_models;
    br_model* dummy;
    br_model* temp;
    br_model* model;
    br_vector3 point;
    br_vector4 plane;
    br_scalar split_pos;
    int axis;
    int swap;
    int min_positive;
    int max_positive;
    int i;

    if (pCar->invulnerable_no_crushage && !pCar->knackered) {
        return;
    }
    if (pCar->field_0x4c8 != 1.0) {
        return;
    }
    bounds = &pCar->collision_info->bb1;
    crush_spec = pCar->car_crush_spec;
    point.v[0] = 0.25f * (bounds->max.v[0] - bounds->min.v[0]);
    point.v[1] = 0.25f * (bounds->max.v[1] - bounds->min.v[1]);
    point.v[2] = 0.25f * (bounds->max.v[2] - bounds->min.v[2]);
    axis = NearestAxis(&pSplit_info->normal);
    point.v[axis] = 0.0f;
    point.v[(axis + 1) % 3] = 0.5f * (bounds->max.v[(axis + 1) % 3] + bounds->min.v[(axis + 1) % 3]);
    point.v[(axis + 2) % 3] = 0.5f * (bounds->max.v[(axis + 2) % 3] + bounds->min.v[(axis + 2) % 3]);
    split_pos = -((BrVector3Dot(&point, &pSplit_info->normal) - pSplit_info->d) / pSplit_info->normal.v[axis]);
    if (pSplit_info->normal.v[axis] < 0.0f) {
        swap = 1;
    } else {
        swap = 0;
    }
    DRActorEnumRecurse(pCar->car_model_actor, MakeCarModelsMaterialsDoubleSided, pCar);
    split_models = crush_spec->field_0x4c4;
    model_actor = crush_spec->model_actor;
    non_car_actor = crush_spec->actor;
    user_crush = pCar->car_model_actor->user;
    plane.v[0] = pSplit_info->normal.v[0];
    plane.v[1] = pSplit_info->normal.v[1];
    plane.v[2] = pSplit_info->normal.v[2];
    plane.v[3] = pSplit_info->d - (plane.v[0] * pCar->car_model_actor->t.t.mat.m[3][0] + plane.v[1] * pCar->car_model_actor->t.t.mat.m[3][1] + plane.v[2] * pCar->car_model_actor->t.t.mat.m[3][2]);
    SplitModel(user_crush->models[0], &split_models[0], &model_actor->model, &plane, 0);
    for (i = 1; i < pCar->count_detail_levels; i++) {
        if (user_crush->models[i] != NULL) {
            SplitModel(user_crush->models[i], &split_models[i], &dummy, &plane, 1);
        }
    }
    non_car = GetNonCar(&gSplit_car_crush_info_buffer, non_car_actor, pCar);
    if (non_car == NULL) {
        for (i = 0; i < pCar->count_detail_levels; i++) {
            BrModelFree(BrModelRemove(split_models[i]));
        }
        BrModelFree(model_actor->model);
        DRActorEnumRecurse(pCar->car_model_actor, MakeCarModelsMaterialsSingleSided, pCar);
        return;
    }
    LoseAllLocalPowerups(pCar);
    while (non_car->collision_info->shape->common.type == kCollisionShapeType_Wireframe) {
        non_car->collision_info->shape = non_car->collision_info->shape->common.next;
    }
    for (i = 0; i < pCar->count_detail_levels; i++) {
        temp = user_crush->models[i];
        user_crush->models[i] = split_models[i];
        split_models[i] = temp;
    }
    pCar->car_model_actor->model = user_crush->models[0];
    SmashEverything(pCar);
    if (gNet_mode != eNet_mode_none) {
        for (i = 0; i < crush_spec->field_0x270; i++) {
            FullyDetachBit(pCar, crush_spec->field_0x274[i].field_0x8);
        }
        MungeDetachLists(crush_spec);
    }
    PipeSingleRelink(gNon_track_actor, non_car_actor);
    BrActorAdd(gNon_track_actor, non_car_actor);
    BrMatrix34Copy(&non_car_actor->t.t.mat, &pCar->car_master_actor->t.t.mat);
    PipeSingleNonCar((tU16)non_car->car_ID, non_car_actor);
    for (child = pCar->car_model_actor->children; child != NULL; child = next_child) {
        next_child = child->next;
        child_user = child->user;
        if ((child_user != NULL && child_user->groove != NULL) || IsAWheelOrPivotActor(child, pCar)) {
            if (BrVector3Dot(&child->t.t.translate.t, &pSplit_info->normal) - pSplit_info->d < 0.0f) {
                PipeSingleRelink(NULL, child);
                BrActorRemove(child);
                PipeSingleRelink(model_actor, child);
                BrActorAdd(model_actor, child);
            }
        } else {
            if (child_user != NULL && child_user->models[0] != NULL) {
                model = child_user->models[0];
                if (model->bounds.min.v[0] * plane.v[0] + model->bounds.min.v[1] * plane.v[1] + model->bounds.min.v[2] * plane.v[2] - plane.v[3] > 0.0f) {
                    min_positive = 1;
                } else {
                    min_positive = 0;
                }
                if (model->bounds.max.v[0] * plane.v[0] + model->bounds.max.v[1] * plane.v[1] + model->bounds.max.v[2] * plane.v[2] - plane.v[3] > 0.0f) {
                    max_positive = 1;
                } else {
                    max_positive = 0;
                }
                if (min_positive == max_positive) {
                    if (!min_positive) {
                        PipeSingleRelink(NULL, child);
                        BrActorRemove(child);
                        PipeSingleRelink(model_actor, child);
                        BrActorAdd(model_actor, child);
                        child->model = model;
                    }
                } else {
                    RemoveBit(child, pCar);
                }
            }
        }
    }
    gCount_crush_detach_list = 0;
    SaveVitalBitsOfObject(&crush_spec->field_0x4d4, pCar->collision_info, pCar);
    SetUpCollisionInfoStuffForSplitHalf(non_car, pCar);
    CalculateCollisionObjectStuffForSplitHalves(split_pos, &crush_spec->field_0x4d4, pCar->collision_info, non_car->collision_info, axis, swap);
    SplitCarCollisionShapes(pCar, non_car->collision_info, pSplit_info);
    crush_spec->field_0x28 = 1;
    for (i = 0; i < (int)REC2_ASIZE(pCar->oldd); i++) {
        pCar->oldd[i] = pCar->ride_height;
    }
    UpdateCollisionObject(non_car->collision_info);
    UpdateCollisionObject(pCar->collision_info);
    pCar->collision_info->bb2.min.v[1] = GetCarOverallBoundsMinY(pCar);
    pCar->number_of_wheels_on_ground = 0;
    for (object = pCar->collision_info->child; object != NULL; object = next_object) {
        if (BrVector3Dot(&object->physics_joint1->field_0x14, &pSplit_info->normal) - pSplit_info->d < 0.0f) {
            PipeSingleNonCar((tU16)((tNon_car_spec*)object->actor->type_data)->car_ID, object->actor);
            next_object = object->next;
            PhysicsRemoveObject(object);
            TellPhysicsJointsHaveChanged(pCar->collision_info);
            PhysicsAddObject(non_car->collision_info, object);
            TellPhysicsJointsHaveChanged(non_car->collision_info);
        } else {
            next_object = object->next;
        }
    }
    AddNonCar(non_car, &gSplit_car_crush_info_buffer.driver);
    crush_spec->field_0x4b8 = 1;
    pCar->use_shell_model = 0;
    crush_spec->field_0x548.v[0] = pSplit_info->normal.v[0];
    crush_spec->field_0x548.v[1] = pSplit_info->normal.v[1];
    crush_spec->field_0x548.v[2] = pSplit_info->normal.v[2];
    crush_spec->field_0x548.v[3] = pSplit_info->d;
    if (axis != 1) {
        pCar->field_0x18c8 = 1;
        pCar->revs = 0.0f;
        if ((pCar != NULL && pCar->driver == eDriver_oppo) || gNet_mode == eNet_mode_host) {
            KnackerThisCar(pCar);
        }
    }
    if (pArg3) {
        ChristmasLights(pCar, gMin_split_damage, gMax_split_damage);
    }
    /* FIXME: PipeSingleSplitWeld takes the plane as a br_vector4 */
    PipeSingleSplitWeld((tU16)pCar->car_ID, (const br_vector4*)pSplit_info, 1);
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

inline void C2_HOOK_FASTCALL QuantizePlane(tSplit_info* pPlane) {
    tCompressed_vector4 compressed;

    CompressVector3((tCompressed_vector3*)&compressed, &pPlane->normal, -1.0f, 1.0f);
    compressed.v[3] = DRScalarToU16(pPlane->d, -2.5f, 2.5f);
    ExpandVector3(&pPlane->normal, (tCompressed_vector3*)&compressed, -1.0f, 1.0f);
    pPlane->d = DRU16ToScalar(compressed.v[3], -2.5f, 2.5f);
}

inline int C2_HOOK_FASTCALL WithinBounds(br_scalar pValue, br_scalar pMin, br_scalar pMax) {

    if (pValue < pMin || pValue > pMax) {
        return 0;
    } else {
        return 1;
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x004307e0
// FUNCTION: CARMA2_SW 0x00430810
// FUNCTION: CARMA2_CHEAT 0x004309b0
int C2_HOOK_FASTCALL SplitCheck(tCar_spec* pCar, int pArg2, const br_vector3* pPlane, float pArg4, tSplit_info* pSplit_info) {
    tCar_crush_spec* crush_spec;
    br_bounds3* bounds;
    br_bounds3* model_bounds;
    br_vector3 size;
    br_vector3 margin;
    br_vector3 p;
    br_scalar min_x;
    br_scalar max_x;
    br_scalar min_z;
    br_scalar max_z;
    br_scalar a;
    br_scalar b;
    br_scalar t;
    int axis;
    int axis1;
    int axis2;
    int found;

    if (pCar->invulnerable_no_crushage && !pCar->knackered) {
        return 0;
    }
    if (pCar->field_0x4c8 != 1.0) {
        return 0;
    }
    crush_spec = pCar->car_crush_spec;
    if (crush_spec == NULL || crush_spec->field_0x144 || crush_spec->field_0x4b8) {
        return 0;
    }
    bounds = &pCar->collision_info->bb1;
    BrVector3Sub(&size, &bounds->max, &bounds->min);
    BrVector3Scale(&margin, &size, 0.25f);
    min_x = bounds->min.v[0] + margin.v[0];
    min_z = bounds->min.v[2] + margin.v[2];
    max_x = bounds->max.v[0] - margin.v[0];
    max_z = bounds->max.v[2] - margin.v[2];
    switch (pArg2) {
    case 0:
            found = 0;
            if ((br_scalar)fabs(pPlane->v[0]) > 0.001f) {
                a = (pPlane->v[2] - bounds->min.v[1] * pPlane->v[1]) / pPlane->v[0];
                b = (pPlane->v[2] - bounds->max.v[1] * pPlane->v[1]) / pPlane->v[0];
                if (QuantizeWithinBounds(0.02f, bounds->min.v[0], bounds->max.v[0], &a)
                    && QuantizeWithinBounds(0.02f, bounds->min.v[0], bounds->max.v[0], &b)
                    && WithinBounds((a + b) * 0.5f, min_x, max_x)) {
                    BrVector3Set(&pSplit_info->normal, -size.v[1], 0.0f, b - a);
                    BrVector3Normalise(&pSplit_info->normal, &pSplit_info->normal);
                    BrVector3Set(&p, a, 0.0f, bounds->min.v[1]);
                    pSplit_info->d = BrVector3Dot(&pSplit_info->normal, &p);
                    found = 1;
                }
            }
            if (!found) {
                if ((br_scalar)fabs(pPlane->v[1]) <= 0.001f) {
                    return 0;
                }
                a = (pPlane->v[2] - bounds->min.v[0] * pPlane->v[0]) / pPlane->v[1];
                b = (pPlane->v[2] - bounds->max.v[0] * pPlane->v[0]) / pPlane->v[1];
                if (!QuantizeWithinBounds(0.02f, bounds->min.v[2], bounds->max.v[2], &a)
                    || !QuantizeWithinBounds(0.02f, bounds->min.v[2], bounds->max.v[2], &b)
                    || !WithinBounds((a + b) * 0.5f, min_z, max_z)) {
                    return 0;
                }
                BrVector3Set(&pSplit_info->normal, b - a, 0.0f, -size.v[0]);
                BrVector3Normalise(&pSplit_info->normal, &pSplit_info->normal);
                BrVector3Set(&p, bounds->min.v[0], 0.0f, a);
                pSplit_info->d = BrVector3Dot(&pSplit_info->normal, &p);
            }
        break;
    case 1:
            BrVector3Set(&pSplit_info->normal, 0.0f, 1.0f, 0.0f);
            pSplit_info->d = pArg4;
            if (!QuantizeWithinBounds(0.02f, bounds->min.v[1], bounds->max.v[1], &pSplit_info->d)) {
                return 0;
            }
        break;
    default:
        return 0;
    }
    model_bounds = &pCar->car_actor->model->bounds;
    axis = NearestAxis(&pSplit_info->normal);
    p.v[axis] = 0.0f;
    axis1 = (axis + 1) % 3;
    axis2 = (axis + 2) % 3;
    p.v[axis1] = (model_bounds->min.v[axis1] + model_bounds->max.v[axis1]) * 0.5f;
    p.v[axis2] = (model_bounds->min.v[axis2] + model_bounds->max.v[axis2]) * 0.5f;
    t = -((BrVector3Dot(&pSplit_info->normal, &p) - pSplit_info->d) / pSplit_info->normal.v[axis]);
    if (t < model_bounds->min.v[axis] + 0.4f / WORLD_SCALE || t > model_bounds->max.v[axis] - 0.4f / WORLD_SCALE) {
        return 0;
    }
    if (BrVector3Dot(&crush_spec->driver_position, &pSplit_info->normal) - pSplit_info->d < 0.0f) {
        BrVector3Negate(&pSplit_info->normal, &pSplit_info->normal);
        pSplit_info->d = -pSplit_info->d;
    }
    QuantizePlane(pSplit_info);
    return 1;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

inline int C2_HOOK_FASTCALL FindForceEdge(const br_vector3* pPoint, const tPhysics_object* pObject, br_vector3* pEdge, br_scalar* pDot) {
    int i;
    int j;
    int count;
    int faces[2];
    tFace_ref* face;

    count = 0;
    for (i = pObject->box_face_start; i < pObject->box_face_end && count < 2; i++) {
        face = &gFace_list__car[i];
        for (j = 0; j < 3; j++) {
            if (PointEdgeDistSq(pPoint, &face->v[j], &face->v[(j + 1) % 3]) < 1.1920929e-7f) {
                faces[count] = i;
                count++;
                BrVector3Sub(pEdge, &face->v[j], &face->v[(j + 1) % 3]);
                break;
            }
        }
    }
    if (count < 2) {
        return 0;
    }
    *pDot = BrVector3Dot(&gFace_list__car[faces[0]].normal, &gFace_list__car[faces[1]].normal);
    return 1;
}


#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x00430e30
// FUNCTION: CARMA2_SW 0x00430e60
// FUNCTION: CARMA2_CHEAT 0x00431000
int C2_HOOK_FASTCALL DoXZSplitting(tPhysics_joint_force* pForces, br_scalar* pImpulses, int pCount) {
    int i;
    tCar_spec* car;
    br_scalar threshold;
    br_scalar dot;
    br_scalar length;
    br_vector3 edge;
    br_vector3 edge_car;
    br_vector3 point;
    br_vector3 line;
    tSplit_info split_info;
    int index;

    if (pCount > 40) {
        pCount = 40;
    }
    for (i = 0; i < pCount; i++) {
        if (pImpulses[i] < 0.01f || pForces[i].object_b != NULL || pForces[i].type != 0 || pForces[i].object_a == NULL) {
            continue;
        }
        car = pForces[i].object_a->owner;
        if (car == NULL || pForces[i].object_a->flags_0x238 != 1 || car == NULL || car->driver <= eDriver_5
                || car->car_crush_spec == NULL || car->car_crush_spec->field_0x4b8 || car->invulnerable_no_crushage) {
            continue;
        }
        threshold = car->collision_info->M * gMin_force_to_split_XZ_per_tonne / (car->softness_factor * car->car_crush_spec->snappability_factor);
        if (pImpulses[i] < threshold) {
            continue;
        }
        if (!FindForceEdge(&pForces[i].point_b, car->collision_info, &edge, &dot)) {
            continue;
        }
        if (!(dot <= (br_scalar)cos(0.1744903177022934))) {
            continue;
        }
        BrMatrix34TApplyV(&edge_car, &edge, &car->collision_info->actor->t.t.mat);
        BrVector3Cross(&split_info.normal, &edge_car, &pForces[i].direction_a);
        BrVector3Normalise(&split_info.normal, &split_info.normal);
        if (fabs(split_info.normal.v[0]) <= 0.707107f && fabs(split_info.normal.v[2]) <= 0.707107f) {
            continue;
        }
        BrVector3Add(&point, &pForces[i].point_a, &car->collision_info->cmpos);
        split_info.d = BrVector3Dot(&split_info.normal, &point);
        line.v[0] = split_info.normal.v[0];
        line.v[1] = split_info.normal.v[2];
        length = BR_LENGTH2(line.v[0], line.v[1]);
        if (length > BR_SCALAR_EPSILON * 2) {
            length = (br_scalar)(1.0 / length);
            line.v[0] *= length;
            line.v[1] *= length;
        } else {
            line.v[0] = 1.0f;
            line.v[1] = 0.0f;
        }
        line.v[2] = line.v[0] * point.v[0] + line.v[1] * point.v[2];
        if (SplitCheck(car, 0, &line, 0.0f, &split_info)) {
            index = i;
            ReduceEffectOfForces(pForces, pImpulses, pCount, &index, 1, threshold);
            SplitCar(car, &split_info, 1);
            return 1;
        }
    }
    return 0;
}


#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

inline int C2_HOOK_FASTCALL DoYSplitting(tPhysics_joint_force* pForces, br_scalar* pImpulses, int pCount) {
    int i;
    int j;
    int split_ok;
    int count_indices;
    tCar_spec* car;
    br_scalar split_y;
    br_scalar total;
    br_scalar threshold;
    int used[40];
    int indices[40];
    tSplit_info split_info;

    if (pCount > 40) {
        pCount = 40;
    }
    for (i = 0; i < pCount; i++) {
        used[i] = 0;
    }
    for (i = 0; i < pCount; i++) {
        if (pImpulses[i] < 0.01f || used[i] || pForces[i].object_b != NULL || pForces[i].object_a == NULL) {
            continue;
        }
        car = pForces[i].object_a->owner;
        if (car == NULL || pForces[i].object_a->flags_0x238 != 1 || car == NULL || car->driver <= eDriver_5
                || car->car_crush_spec == NULL || car->car_crush_spec->field_0x4b8 || car->invulnerable_no_crushage) {
            continue;
        }
        split_ok = 1;
        split_y = car->car_crush_spec->split_y_pos - car->collision_info->cmpos.v[1];
        if (pForces[i].point_a.v[1] < split_y) {
            split_ok = 0;
        } else {
            indices[0] = i;
            count_indices = 1;
            total = pImpulses[i];
        }
        used[i] = 1;
        for (j = i + 1; j < pCount; j++) {
            if (pImpulses[j] < 0.01f || used[j] || pForces[j].object_b != NULL || pForces[j].object_a->owner != car) {
                continue;
            }
            if (split_ok) {
                if (pForces[j].point_a.v[1] < split_y) {
                    split_ok = 0;
                } else {
                    indices[count_indices] = j;
                    total += pImpulses[j];
                    count_indices++;
                }
            }
            used[j] = 1;
        }
        if (split_ok) {
            threshold = car->collision_info->M * gMin_force_to_split_Y_per_tonne / (car->softness_factor * car->car_crush_spec->snappability_factor);
            if (total > threshold && SplitCheck(car, 1, NULL, car->car_crush_spec->split_y_pos, &split_info)) {
                ReduceEffectOfForces(pForces, pImpulses, pCount, indices, count_indices, threshold);
                SplitCar(car, &split_info, 1);
                return 1;
            }
        }
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x0042dfd0
// FUNCTION: CARMA2_SW 0x0042e040
// FUNCTION: CARMA2_CHEAT 0x0042e170
int C2_HOOK_FASTCALL DoSplitting(tPhysics_joint_force* pForces, br_scalar* pImpulses, int pCount) {

    if (DoXZSplitting(pForces, pImpulses, pCount)) {
        return 1;
    }
    if (DoYSplitting(pForces, pImpulses, pCount)) {
        return 1;
    }
    return 0;
}

// DoJointSnapping

inline int C2_HOOK_FASTCALL PointIsOutsideShape(const br_vector3* pPoint, const tCollision_shape_polyhedron_data* pPolyhedron) {
    int i;

    for (i = 0; i < pPolyhedron->count_planes; i++) {
        if (BrVector3Dot(&pPolyhedron->planes[i], pPoint) + pPolyhedron->planes[i].v[3] < -1e-5) {
            return 1;
        }
    }
    return 0;
}

inline int C2_HOOK_FASTCALL PointIsOutsideLimits(const tCar_crush_shape_info* pShape, int pPoint_index, const tCar_crush_limits* pLimits) {
    int i;
    int bits;

    bits = pShape->field_0x18[pPoint_index].field_0x28;
    for (i = 0; i < 3; i++) {
        if (pShape->field_0x18[pPoint_index].field_0x18.v[i] < pLimits->limits[i][0].values[bits & 0x3]) {
            return 1;
        }
        bits >>= 2;
        if (pShape->field_0x18[pPoint_index].field_0x18.v[i] > pLimits->limits[i][1].values[bits & 0x3]) {
            return 1;
        }
        bits >>= 2;
    }
    return 0;
}

inline void C2_HOOK_FASTCALL ClipPointToPolyhedron(br_vector3* pPoint, const tCollision_shape_polyhedron_data* pPolyhedron) {
    int i;
    br_scalar distance;
    br_vector3 offset;

    for (i = 0; i < pPolyhedron->count_planes; i++) {
        distance = BrVector3Dot(&pPolyhedron->planes[i], pPoint) + pPolyhedron->planes[i].v[3];
        if (distance < 0.0f) {
            BrVector3Scale(&offset, &pPolyhedron->planes[i], -distance);
            BrVector3Accumulate(pPoint, &offset);
        }
    }
}

inline void C2_HOOK_FASTCALL QuantizeVector3(br_vector3* pV) {
    tCompressed_vector3 compressed;

    CompressVector3(&compressed, pV, -2.5f, 2.5f);
    ExpandVector3(pV, &compressed, -2.5f, 2.5f);
}

inline int C2_HOOK_FASTCALL MoveCarToSensiblePlace(tCar_spec* pCar) {
    br_vector3 original_pos;
    br_vector3 last_direction;
    br_vector3 direction;
    br_scalar step;
    int i;

    step = 0.007246377f;
    BrVector3Set(&last_direction, 0.0f, 0.0f, 0.0f);
    BrVector3Copy(&original_pos, (br_vector3*)pCar->collision_info->transform_matrix.m[3]);
    for (i = 0; i < 10; i++) {
        if (TestForCarInSensiblePlace(pCar, &direction)) {
            return 1;
        }
        if (BrVector3Dot(&direction, &last_direction) > 0.707107f) {
            step *= 2.0f;
        } else {
            BrVector3Copy(&last_direction, &direction);
            step = 0.007246377f;
        }
        BrVector3Scale(&direction, &direction, step);
        BrVector3Accumulate((br_vector3*)pCar->collision_info->transform_matrix.m[3], &direction);
    }
    BrVector3Copy((br_vector3*)pCar->collision_info->transform_matrix.m[3], &original_pos);
    return 0;
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x004349c0
// FUNCTION: CARMA2_SW 0x004349f0
// FUNCTION: CARMA2_CHEAT 0x00434bb0
int C2_HOOK_FASTCALL SwapShapesIfPossible(tCar_spec* pCar_spec) {
    tCar_crush_spec* car_crush;
    tCar_crush_shape_info* shape;
    tCollision_shape_polyhedron* first_poly;
    tCollision_shape_polyhedron* last_poly;
    tCollision_shape_polyhedron* poly;
    tPhysics_shape* original_shape;
    int i;
    int j;

    car_crush = pCar_spec->car_crush_spec;
    if (car_crush == NULL || car_crush->count_shapes == 0 || car_crush->field_0x4 == NULL) {
        return 0;
    }
    if (!car_crush->version_le_100) {
        car_crush->expand_bounding_box = 0;
        return 0;
    }
    first_poly = NULL;
    last_poly = NULL;
    for (i = 0; i < car_crush->count_shapes; i++) {
        shape = &car_crush->field_0x4[i];
        if (shape->field_0x8) {
            continue;
        }
        if (car_crush->expand_bounding_box & 0x4) {
            for (j = 0; j < shape->count_points; j++) {
                ClipPointToPolyhedron(&shape->field_0x18[j].field_0x18, &shape->field_0x0->polyhedron);
                if (PointIsOutsideShape(&shape->field_0x18[j].field_0x18, &shape->field_0x0->polyhedron)
                    || PointIsOutsideLimits(shape, j, &car_crush->field_0xbc)) {
                    BrVector3Copy(&shape->field_0x18[j].field_0x18, &shape->field_0x18[j].field_0xc);
                }
                if (DRVector3TestForNan(&shape->field_0x18[j].field_0x18)) {
                    PDEnterDebugger("NaN");
                }
            }
        }
        if (car_crush->expand_bounding_box & 0x2) {
            shape->field_0x4->polyhedron.count_points = shape->count_points;
            for (j = 0; j < shape->count_points; j++) {
                if (gNet_mode != eNet_mode_none) {
                    QuantizeVector3(&shape->field_0x18[j].field_0x18);
                }
                BrVector3Copy(&shape->field_0x4->polyhedron.points[j], &shape->field_0x18[j].field_0x18);
            }
            FillInShape((tPhysics_shape*)shape->field_0x4);
        }
        if (first_poly == NULL) {
            first_poly = shape->field_0x4;
        }
        if (last_poly != NULL) {
            last_poly->common.next = (tPhysics_shape*)shape->field_0x4;
        }
        last_poly = shape->field_0x4;
    }
    if (first_poly == NULL) {
        return 0;
    }
    original_shape = pCar_spec->collision_info->shape;
    SwapCarShapes(pCar_spec, (tPhysics_shape*)first_poly);
    if (!(car_crush->expand_bounding_box & 0x4) && !MoveCarToSensiblePlace(pCar_spec)) {
        SwapCarShapes(pCar_spec, original_shape);
        return 1;
    }
    if (car_crush->expand_bounding_box & 0x8) {
        BrVector3Copy(&pCar_spec->collision_info->cmpos, &car_crush->field_0x10);
    }
    car_crush->expand_bounding_box = 0;
    for (i = 0; i < car_crush->count_shapes; i++) {
        shape = &car_crush->field_0x4[i];
        if (!shape->field_0x8) {
            poly = shape->field_0x0;
            shape->field_0x0 = shape->field_0x4;
            shape->field_0x4 = poly;
            for (j = 0; j < shape->count_points; j++) {
                BrVector3Copy(&shape->field_0x18[j].field_0xc, &shape->field_0x18[j].field_0x18);
            }
        }
    }
    car_crush->field_0x28 = 1;
    SetHierarchyDoingNothingFlag(pCar_spec->collision_info, 0);
    return 0;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// DoShapeSwapping

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// STUB: CARMA2_HW 0x00434f60
// STUB: CARMA2_SW 0x00434f90
// STUB: CARMA2_CHEAT 0x00435150
void C2_HOOK_FASTCALL BendPoint(br_vector3* pPoint, const tBend_point_context* pContext) {
    NOT_IMPLEMENTED();
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// EdgeCrossesZPlane

// BendCollisionShape

// BendCollisionShapes

// BendModel

// BendModels

// BrAngleToSignedDegree

// BendWheels

// BendActor

// BendOtherThings

// ReAttachOrFullyDetachDifficultBits

// BendCar

// QuantizeAngle

// BendCarOneForce

// DoBending

// FUNCTION: CARMA2_HW 0x00431590
// FUNCTION: CARMA2_SW 0x004315c0
// FUNCTION: CARMA2_CHEAT 0x00431760
void C2_HOOK_CDECL JitModelUpdate(br_actor* pActor, br_model* pModel, br_material* pMaterial, void* pOrder_table, br_uint_8 pStyle, int pOn_screen) {

    (void)pOn_screen;
    BrModelUpdate(pModel, BR_MODU_VERTEX_POSITIONS);
    pModel->flags &= ~BR_MODF_CUSTOM;
    BrZsModelRender(pActor, pModel, pMaterial, pOrder_table, pStyle, BrOnScreenCheck(&pModel->bounds), 0);
}

// FUNCTION: CARMA2_HW 0x004315e0
// FUNCTION: CARMA2_SW 0x00431610
// FUNCTION: CARMA2_CHEAT 0x004317b0
void C2_HOOK_FASTCALL SetModelForUpdate(br_model* pModel) {
    tUser_detail_level_model* user_detail_model;

    if ((pModel->flags & BR_MODF_CUSTOM) != 0 && pModel->user != NULL) {
        user_detail_model = pModel->user;
        user_detail_model->field_0x0 = 1;
    } else {
        pModel->custom = JitModelUpdate;
        pModel->flags |= BR_MODF_CUSTOM;
    }
}

// FUNCTION: CARMA2_HW 0x00435d40
// FUNCTION: CARMA2_SW 0x00435d70
// FUNCTION: CARMA2_CHEAT 0x00435f30
void C2_HOOK_FASTCALL RandomlyXZSplitCar(tCar_spec* pCar) {
    br_bounds3* bounds;
    float angle;
    br_vector3 plane;
    tSplit_info split_info;

    bounds = &pCar->collision_info->bb1;
    angle = FRandomBetween(0.0f, 6.2831855f);
    plane.v[0] = (float)sin(angle);
    plane.v[1] = (float)cos(angle);
    plane.v[2] = plane.v[0] * ((bounds->min.v[0] + bounds->max.v[0]) * 0.5f) + plane.v[1] * ((bounds->min.v[2] + bounds->max.v[2]) * 0.5f);
    if (SplitCheck(pCar, 0, &plane, 0.0f, &split_info)) {
        SplitCar(pCar, &split_info, 0);
    }
}

// RandomlyBendCar

// STUB: CARMA2_HW 0x00431610
// STUB: CARMA2_SW 0x00431640
// STUB: CARMA2_CHEAT 0x004317e0
void C2_HOOK_FASTCALL TotallySpamTheCar(tCar_spec* pCar, br_scalar pDamage) {
    NOT_IMPLEMENTED();
}

// FUNCTION: CARMA2_HW 0x00435dd0
// FUNCTION: CARMA2_SW 0x00435e00
// FUNCTION: CARMA2_CHEAT 0x00435fc0
intptr_t C2_HOOK_FASTCALL DRActorEnumRecurseUltraPlus(br_actor* pActor, br_actor_enum_cbfn* pCallback, void* pArg) {
    intptr_t result;
    br_actor* actor;
    br_actor* next;

    actor = pActor;
    for (pActor = pActor->children; pActor != NULL; pActor = next) {
        next = pActor->next;
        result = DRActorEnumRecurseUltraPlus(pActor, pCallback, pArg);
        if (result != 0) {
            return result;
        }
    }
    return pCallback(actor, pArg);
}

// FireOffBitsCB

// FireSomeBitsOffCar

// DoSpams

// CrushBendFlapRend

// SphericizeModel

// SphericizePhysics

// STUB: CARMA2_HW 0x004391d0
// STUB: CARMA2_SW 0x00439210
// STUB: CARMA2_CHEAT 0x004393e0
void C2_HOOK_FASTCALL SphericizeCar(tCar_spec* pCar) {
    NOT_IMPLEMENTED();
}

// FUNCTION: CARMA2_HW 0x004398d0
// FUNCTION: CARMA2_SW 0x00439910
// FUNCTION: CARMA2_CHEAT 0x00439af0
intptr_t C2_HOOK_CDECL BattenDownTheHatches(br_actor* pActor, void* pUser) {
    tUser_crush_data* user_crush_data = pActor->user;
    tCar_crush_buffer_entry* crush_data;
    tCar_spec* car_spec = pUser;

    if (user_crush_data == NULL) {
        return 0;
    }
    crush_data = user_crush_data->crush_data;
    if (crush_data == NULL) {
        return 0;
    }
    if (crush_data->flap_data == NULL) {
        return 0;
    }
    if (crush_data->flap_data->field_0x0 && !crush_data->flap_data->kev_o_flap) {
        StopFlapping(pActor, car_spec);
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x004398c0
// FUNCTION: CARMA2_SW 0x00439900
// FUNCTION: CARMA2_CHEAT 0x00439ae0
int C2_HOOK_FASTCALL BattenDownTheObjects(tPhysics_object* pCollision_info, void* pUser_data) {
    DRActorEnumRecurse(pCollision_info->actor, BattenDownTheHatches, pUser_data);
    return 0;
}

// FUNCTION: CARMA2_HW 0x00439fd0
// FUNCTION: CARMA2_SW 0x0043a010
// FUNCTION: CARMA2_CHEAT 0x0043a1f0
void C2_HOOK_FASTCALL CompletelyUnBendCollisionShape(tCar_crush_shape_info* pShape) {
    int i;

    pShape->count_points = pShape->original_count_points;
    for (i = 0; i < pShape->count_points; i++) {
        BrVector3Copy(&pShape->field_0x18[i].field_0x18, &pShape->field_0x18[i].field_0x2c);
    }
}

inline void C2_HOOK_FASTCALL CompletelyUnBendCollisionShapes(tCar_spec* pCar_spec) {
    int i;

    for (i = 0; i < pCar_spec->car_crush_spec->count_shapes; i++) {
        CompletelyUnBendCollisionShape(&pCar_spec->car_crush_spec->field_0x4[i]);
    }
    pCar_spec->car_crush_spec->expand_bounding_box = 3;
}

// FUNCTION: CARMA2_HW 0x0043a010
// FUNCTION: CARMA2_SW 0x0043a050
// FUNCTION: CARMA2_CHEAT 0x0043a230
inline void C2_HOOK_FASTCALL CompletelyUnBendWheels(tCar_spec* pCar_spec) {
    br_actor* actor;
    tGroovidelic_spec* groove;
    br_vector3 delta;
    int i;

    for (i = 0; i < (int)REC2_ASIZE(pCar_spec->wheel_actors); i++) {

        actor = pCar_spec->pivot_actors[i];
        if (actor == NULL) {
            actor = pCar_spec->wheel_actors[i];
            if (actor == NULL) {
                continue;
            }
        }
        groove = ActorsGroove(actor);
        if (groove != NULL && groove->path_type == eGroove_path_straight) {
            br_vector3* centre = &groove->path_data.straight_info.centre;

            BrVector3Negate(&delta, centre);
            BrVector3Copy(centre, &pCar_spec->car_crush_spec->field_0x1ec[i]);
            BrVector3Accumulate(&delta, centre);
            PipeSingleVector3(centre, &delta);
        }
    }

    for (i = 0; i < REC2_ASIZE(pCar_spec->wpos); i++) {
        BrVector3Copy(&pCar_spec->wpos[i], &pCar_spec->car_crush_spec->field_0x234[i]);
    }
    SetCarSuspGiveAndHeight(pCar_spec, 1.0f, 1.0f, 1.f, 0.0f, 0.0f);
    pCar_spec->field_0x1260 = 0.0f;
}

inline void C2_HOOK_FASTCALL CompletelyUnBendOtherThings(tCar_spec* pCar_spec) {

    CompletelyUnBendCollisionShapes(pCar_spec);
    CompletelyUnBendWheels(pCar_spec);
    BrVector3Copy(&pCar_spec->collision_info->cmpos, &pCar_spec->car_crush_spec->field_0x264);
}

// FUNCTION: CARMA2_HW 0x00439910
// FUNCTION: CARMA2_SW 0x00439950
// FUNCTION: CARMA2_CHEAT 0x00439b30
intptr_t C2_HOOK_CDECL EnableGroovers(br_actor* pActor, void* pData) {
    tUser_crush_data* user_crush;

    user_crush = pActor->user;
    if (user_crush != NULL && user_crush->groove != NULL) {
        PipeSingleGrooveOnOff(1, pActor, 0x3);
        EnableGroovidelic(pActor, 0x3);
        PipeSingleTransformType(pActor, BR_TRANSFORM_MATRIX34_LP);
        pActor->t.type = BR_TRANSFORM_MATRIX34_LP;
    }
    return 0;
}

inline void C2_HOOK_FASTCALL DoCompletelyUnBentThings(tCar_spec* pCar_spec) {

    pCar_spec->car_crush_spec->field_0x144 = 0;
    CompletelyUnBendOtherThings(pCar_spec);
    DRActorEnumRecurse(pCar_spec->car_model_actor, EnableGroovers, NULL);
}

// FUNCTION: CARMA2_HW 0x00439960
// FUNCTION: CARMA2_SW 0x004399a0
// FUNCTION: CARMA2_CHEAT 0x00439b80
void C2_HOOK_FASTCALL TotallyRepairCarCollisionShapes(tCar_spec* pCar_spec) {
    int i;

    for (i = 0; i < pCar_spec->car_crush_spec->count_shapes; i++) {
        tCar_crush_shape_info* shape_info = &pCar_spec->car_crush_spec->field_0x4[i];
        int j;

        for (j = 0; j < shape_info->count_points; j++) {
            BrVector3Copy(&shape_info->field_0x18[j].field_0x18, &shape_info->field_0x18[j].field_0x0);
            if (DRVector3TestForNan(&shape_info->field_0x18[j].field_0x18)) {
                PDEnterDebugger("NaN");
            }
        }
    }
    pCar_spec->car_crush_spec->expand_bounding_box = 3;
}

inline void C2_HOOK_FASTCALL TotallyRepairModel(br_model* pModel) {
    tUser_detail_level_model* user_detail_model;
    tModel_detail_vertex_data* vertex_detail_data;
    tU16 i;
    br_vector3 vector_mash[1024];

    if (pModel == NULL) {
        return;
    }
    user_detail_model = pModel->user;
    if (user_detail_model == NULL) {
        return;
    }
    vertex_detail_data = user_detail_model->field_0x4;
    if (vertex_detail_data == NULL) {
        return;
    }
    if (pModel->nvertices > REC2_ASIZE(vector_mash)) {
        PDFatalError("Holy polygons Batman! There's a lot of vertices on that model.");
    }
    for (i = 0; i < pModel->nvertices; i++) {
        br_vector3 pos;

        ExpandVector3(&pos, &vertex_detail_data[i].p, -10.f, 10.f);
        BrVector3Sub(&vector_mash[i], &pos, &pModel->vertices[i].p);
        BrVector3Copy(&pModel->vertices[i].p, &pos);
        vertex_detail_data[i].flags &= ~0x4;
    }
    AddModelMashToPipingSession(pModel, vector_mash);
    SetModelForUpdate(pModel);
}

// FUNCTION: CARMA2_HW 0x00439a20
// FUNCTION: CARMA2_SW 0x00439a60
// FUNCTION: CARMA2_CHEAT 0x00439c40
intptr_t C2_HOOK_CDECL TotallyRepairModels(br_actor* pActor, void* pUser) {
    tCar_spec* car_spec;
    tUser_crush_data* user_crush;
    tCar_crush_buffer_entry* crush_data;
    int i;

    car_spec = pUser;
    user_crush = pActor->user;
    if (user_crush == NULL) {
        return 0;
    }
    for (i = 0; i < car_spec->count_detail_levels; i++) {
        TotallyRepairModel(user_crush->models[i]);
    }
    crush_data = user_crush->crush_data;
    if (crush_data != NULL) {
        TotallyRepairSmash(car_spec, crush_data);
        crush_data->field_0x2c = 0;
        if (crush_data->flap_data != NULL && !crush_data->flap_data->kev_o_flap) {
            crush_data->flap_data->field_0x15 = 0;
            crush_data->flap_data->field_0x14 = 1;
            crush_data->flap_data->field_0x18 = 0.0f;
        }
        if (crush_data->detach_data != NULL) {
            crush_data->detach_data->field_0x0 = 0.0f;
        }
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x00439a10
// FUNCTION: CARMA2_SW 0x00439a50
// FUNCTION: CARMA2_CHEAT 0x00439c30
int C2_HOOK_FASTCALL TotallyRepairObject(tPhysics_object* pCollision_info, void* pUser_data) {
    DRActorEnumRecurse(pCollision_info->actor, TotallyRepairModels, pUser_data);
    return 0;
}

// FUNCTION: CARMA2_HW 0x0043b2a0
// FUNCTION: CARMA2_SW 0x0043b2f0
// FUNCTION: CARMA2_CHEAT 0x0043b4d0
void C2_HOOK_FASTCALL SendReAttachAllBits(tCar_spec* pCar) {
    tNet_message* message;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_reattach_all_bits, player, 0x4);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNet_message_chunk_reattach_all_bits, time, 0x8);
    C2_HOOK_BUG_ON(sizeof(tNet_message_chunk_reattach_all_bits) != 0xc);

    message = NetBuildGuaranteedMessage(eNet_message_chunk_type_reattach_all_bits, 0);
    message->contents.reattach_all_bits.player = NetPlayerFromCar(pCar)->ID;
    message->contents.reattach_all_bits.time = gPHIL_last_physics_tick + 120;
    NetGuaranteedSendMessageToEverybody(gCurrent_net_game, message, NULL);
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x00439510
// FUNCTION: CARMA2_SW 0x00439550
// FUNCTION: CARMA2_CHEAT 0x00439720
void C2_HOOK_FASTCALL TotallyRepairACar(tCar_spec* pCar_spec) {
    int i;
    tCar_crush_spec* car_crush;

#ifdef REC2_CHEAT
    if (gArrow_mode) {
        return;
    }
#endif
    StopCarSmokingInstantly(pCar_spec);
    if (ARIsActionReplayAvailable()) {
        PipeInstantUnSmudge(pCar_spec);
    }
    pCar_spec->repair_time += 100000;
    for (i = 0; i < (int)REC2_ASIZE(pCar_spec->damage_units); i++) {
        pCar_spec->damage_units[i].damage_level = 0;
        pCar_spec->damage_units[i].last_level = 0;
        pCar_spec->damage_units[i].smoke_last_level = 0;
    }
    if (pCar_spec->use_shell_model) {
        return;
    }
    car_crush = pCar_spec->car_crush_spec;
    if (car_crush == NULL) {
        return;
    }
    if (car_crush->field_0x4b8) {
        WeldCar(pCar_spec);
    }
    for (i = 0; i < car_crush->field_0x2b0; i++) {
        ReAttachBit(pCar_spec, car_crush->field_0x2b4[i].field_0x4, car_crush->field_0x2b4[i].field_0x0, NULL);
    }
    car_crush->field_0x2b0 = 0;
    for (i = 0; i < car_crush->field_0x270; i++) {
        ReAttachBit(pCar_spec, car_crush->field_0x274[i].field_0x4, car_crush->field_0x274[i].field_0x0, car_crush->field_0x274[i].field_0x8);
    }
    car_crush->field_0x270 = 0;
    DRActorEnumRecurse(pCar_spec->car_model_actor, MakeCarModelsMaterialsSingleSided, pCar_spec);
    PipeSingleDSModel(0, pCar_spec);
    if (car_crush->field_0x144) {
        DoCompletelyUnBentThings(pCar_spec);
    }
    ARStartPipingSession(ePipe_chunk_model_mash);
    PhysicsObjectRecurse(pCar_spec->collision_info, TotallyRepairObject, pCar_spec);
    AREndPipingSession();
    dr_dprintf("TotallyRepairACar() - Point 7");
    TotallyRepairCarCollisionShapes(pCar_spec);
    dr_dprintf("TotallyRepairACar() - Point 8");
    PhysicsObjectRecurse(pCar_spec->collision_info, BattenDownTheObjects, pCar_spec);
    dr_dprintf("TotallyRepairACar() - Point 9");
    if (gProgram_state.prog_status != eProg_idling) {
        dr_dprintf("TotallyRepairACar() - Point 10");
        SwapShapesIfPossible(pCar_spec);
    }
    dr_dprintf("TotallyRepairACar() - Point 11");
    pCar_spec->use_shell_model = 1;
    RemoveCarFromCrushLists(pCar_spec);
    dr_dprintf("TotallyRepairACar() - Point 12");
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x00439bf0
// FUNCTION: CARMA2_SW 0x00439c30
// FUNCTION: CARMA2_CHEAT 0x00439e10
void C2_HOOK_FASTCALL TotallyRepairCar(void) {

    if (!gArrow_mode) {
        TotallyRepairACar(&gProgram_state.current_car);
    }
}

// AddTotalDeflectionOfModel

// AddTotalDeflection

// RepairModel

// RepairModels

// UnBendModel

// UnBendModels

// UnBendActor

// FUNCTION: CARMA2_HW 0x0043aa20
// FUNCTION: CARMA2_SW 0x0043aa70
// FUNCTION: CARMA2_CHEAT 0x0043ac40
void C2_HOOK_FASTCALL UnBendCollisionShape(tCar_crush_shape_info* pShape, const tBend_point_context* pContext) {
    int i;

    for (i = 0; i < pShape->count_points; i++) {
        BrVector3Copy(&pShape->field_0x18[i].field_0x18, &pShape->field_0x18[i].field_0x2c);
        BendPoint(&pShape->field_0x18[i].field_0x18, pContext);
    }
}

// UnBendCollisionShapes

// UnBendWheels

// UnBendOtherThings

// FUNCTION: CARMA2_HW 0x0043ac90
// FUNCTION: CARMA2_SW 0x0043ace0
// FUNCTION: CARMA2_CHEAT 0x0043aeb0
br_scalar C2_HOOK_FASTCALL NormalizedAngle(br_angle pAngle) {
    if (pAngle < BR_ANGLE_DEG(180)) {
        return (br_scalar)(pAngle / (double)BR_ONE_LS);
    } else {
        return (br_scalar)((br_angle)-pAngle / (double)BR_ONE_LS);
    }
}

// CalculateAmountRepairedFraction

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// STUB: CARMA2_HW 0x00439c30
// STUB: CARMA2_SW 0x00439c70
// STUB: CARMA2_CHEAT 0x00439e50
br_scalar C2_HOOK_FASTCALL UnBendCar(tCar_spec* pCar_spec, tU32 pDelta_time, br_scalar* pOriginal_amount) {
    NOT_IMPLEMENTED();
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x00439c10
// FUNCTION: CARMA2_SW 0x00439c50
// FUNCTION: CARMA2_CHEAT 0x00439e30
void C2_HOOK_FASTCALL CompletelyUnBendCar(tCar_spec* pCar_spec) {
    br_scalar original_amount;

    UnBendCar(pCar_spec, 2000, &original_amount);
}

// ReAttachBits

// RepairObject

// FUNCTION: CARMA2_HW 0x0043b740
// FUNCTION: CARMA2_SW 0x0043b790
// FUNCTION: CARMA2_CHEAT 0x0043b970
void C2_HOOK_FASTCALL RepairCarCollisionShapes(tCar_spec* pCar, float pStep) {
    tCar_crush_shape_info* shape_info;
    br_vector3* point;
    const br_vector3* target;
    float value;
    int i;
    int j;
    int axis;

    for (i = 0; i < pCar->car_crush_spec->count_shapes; i++) {
        shape_info = &pCar->car_crush_spec->field_0x4[i];
        for (j = 0; j < shape_info->count_points; j++) {
            point = &shape_info->field_0x18[j].field_0x18;
            target = &shape_info->field_0x18[j].field_0x0;
            for (axis = 0; axis < 3; axis++) {
                if (point->v[axis] > target->v[axis]) {
                    value = point->v[axis] - pStep;
                    point->v[axis] = value;
                    if (value < target->v[axis]) {
                        point->v[axis] = target->v[axis];
                    }
                } else if (point->v[axis] < target->v[axis]) {
                    value = point->v[axis];
                    point->v[axis] = value + pStep;
                    if (target->v[axis] < value + pStep) {
                        point->v[axis] = target->v[axis];
                    }
                }
            }
            if (DRVector3TestForNan(point)) {
                PDEnterDebugger("NaN");
            }
        }
    }
    pCar->car_crush_spec->expand_bounding_box = 3;
}

// RepairCar2

// RepairCar

inline void C2_HOOK_FASTCALL RestoreVitalBitsOfObject(tPhysics_object* pObject, const tCar_vital_bits* pVital_bits) {

    pObject->actor = pVital_bits->actor;
    pObject->M = pVital_bits->M;
    BrVector3Copy(&pObject->I, &pVital_bits->I);
    BrVector3Copy(&pObject->cmpos, &pVital_bits->cmpos);
    BrVector3Copy(&pObject->field_0x54, &pVital_bits->field_0x50);
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x0043b8a0
// FUNCTION: CARMA2_SW 0x0043b8f0
// FUNCTION: CARMA2_CHEAT 0x0043bad0
void C2_HOOK_FASTCALL WeldCar(tCar_spec* pCar_spec) {
    tCar_crush_spec* crush_spec;
    tNon_car_spec* non_car;
    tPhysics_object* object;
    tPhysics_object* next;
    tPhysics_shape* last_shape;
    tUser_crush_data* user_crush;
    br_actor* actor;
    char s[256];
    int i;

    crush_spec = pCar_spec->car_crush_spec;
    if (!crush_spec->field_0x4b8) {
        return;
    }
    LoseAllLocalPowerups(pCar_spec);
    non_car = crush_spec->actor->type_data;
    if (non_car != NULL) {
        while (non_car->collision_info->shape->common.type == kCollisionShapeType_Wireframe) {
            non_car->collision_info->shape = non_car->collision_info->shape->common.next;
        }
        for (object = non_car->collision_info->child; object != NULL; object = next) {
            PipeSingleNonCar((tU16)((tNon_car_spec*)object->actor->type_data)->car_ID, object->actor);
            next = object->next;
            PhysicsRemoveObject(object);
            PhysicsAddObject(pCar_spec->collision_info, object);
        }
        PipeSingleNonCar((tU16)non_car->car_ID, crush_spec->actor);
        RemoveNonCar(non_car);
    }
    while (crush_spec->model_actor->children != NULL) {
        actor = crush_spec->model_actor->children;
        PipeSingleRelink(NULL, actor);
        BrActorRemove(actor);
        PipeSingleRelink(pCar_spec->car_model_actor, actor);
        BrActorAdd(pCar_spec->car_model_actor, actor);
    }
    for (i = 0; i < crush_spec->field_0x494; i++) {
        PipeSingleRelink(pCar_spec->car_model_actor, crush_spec->field_0x498[i]);
        BrActorAdd(pCar_spec->car_model_actor, crush_spec->field_0x498[i]);
    }
    crush_spec->field_0x494 = 0;
    user_crush = pCar_spec->car_model_actor->user;
    for (i = 0; i < pCar_spec->count_detail_levels; i++) {
        if (user_crush->models[i] != NULL) {
            BrModelFree(BrModelRemove(user_crush->models[i]));
            user_crush->models[i] = crush_spec->field_0x4c4[i];
        }
    }
    pCar_spec->car_model_actor->model = user_crush->models[0];
    BrModelFree(BrModelRemove(crush_spec->model_actor->model));
    PipeSingleRelink(NULL, crush_spec->actor);
    BrActorRemove(crush_spec->actor);
    DRActorEnumRecurse(pCar_spec->car_model_actor, MakeCarModelsMaterialsSingleSided, pCar_spec);
    last_shape = NULL;
    for (i = 0; i < crush_spec->count_shapes; i++) {
        if (!crush_spec->field_0x4[i].field_0x8) {
            if (last_shape != NULL) {
                last_shape->common.next = (tPhysics_shape*)crush_spec->field_0x4[i].field_0x0;
            } else {
                pCar_spec->collision_info->shape = (tPhysics_shape*)crush_spec->field_0x4[i].field_0x0;
            }
            last_shape = (tPhysics_shape*)crush_spec->field_0x4[i].field_0x0;
        }
    }
    if (last_shape != NULL) {
        last_shape->common.next = NULL;
    }
    UpdateCollisionObject(pCar_spec->collision_info);
    pCar_spec->collision_info->bb2.min.v[1] = GetCarOverallBoundsMinY(pCar_spec);
    pCar_spec->number_of_wheels_on_ground = 0;
    RestoreVitalBitsOfObject(pCar_spec->collision_info, &crush_spec->field_0x4d4);
    pCar_spec->collision_info->box_face_ref = gFace_num__car - 2;
    SetCarSuspGiveAndHeight(pCar_spec, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f);
    pCar_spec->car_crush_spec->field_0x28 = 1;
    pCar_spec->field_0x18c8 = 0;
    crush_spec->field_0x4b8 = 0;
    if (gProgram_state.racing) {
        DRS3StartSound3D(gCar_outlet, 5252,
            &pCar_spec->collision_info->actor->t.t.translate.t, &gZero_v__car,
            1, 255, IRandomBetween(S3_FIXED_INT(0.875f), S3_FIXED_INT(1.125f)), S3_FIXED_INT(1));
    }
    if (pCar_spec != NULL && pCar_spec->driver == eDriver_local_human) {
        SpendCredits(2000);
        sprintf(s, "%s %d", "REPAIR COST", 2000);
        NewTextHeadupSlot(4, 0, 1500, -4, s);
    }
    PipeSingleSplitWeld((tU16)pCar_spec->car_ID, &crush_spec->field_0x548, 0);
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// ARCompressCrush

// ARApplyCrush

// ARUndoCrush

// FUNCTION: CARMA2_HW 0x0043bf30
// FUNCTION: CARMA2_SW 0x0043bf80
// FUNCTION: CARMA2_CHEAT 0x0043c180
void C2_HOOK_FASTCALL ARCompressModelMash(tCompressed_vector3* pDest, br_model* pModel, br_vector3* pSrc) {
    tU16 i;

    for (i = 0; i < pModel->nvertices; i++) {
        CompressVector3(&pDest[i], &pSrc[i], -10.0f, 10.0f);
    }
}

// FUNCTION: CARMA2_HW 0x0043bf80
// FUNCTION: CARMA2_SW 0x0043bfd0
// FUNCTION: CARMA2_CHEAT 0x0043c1d0
void C2_HOOK_FASTCALL ARApplyModelMash(br_model* pModel, tCompressed_vector3* pSrc) {
    tU16 i;
    br_vector3 delta;

    for (i = 0; i < pModel->nvertices; i++) {
        ExpandVector3(&delta, &pSrc[i], -10.0f, 10.0f);
        BrVector3Accumulate(&pModel->vertices[i].p, &delta);
    }
    SetModelForUpdate(pModel);
}

// FUNCTION: CARMA2_HW 0x0043c030
// FUNCTION: CARMA2_SW 0x0043c080
// FUNCTION: CARMA2_CHEAT 0x0043c280
void C2_HOOK_FASTCALL ARUndoModelMash(br_model* pModel, tCompressed_vector3* pSrc) {
    tU16 i;
    br_vector3 delta;

    for (i = 0; i < pModel->nvertices; i++) {
        ExpandVector3(&delta, &pSrc[i], -10.0f, 10.0f);
        BrVector3Sub(&pModel->vertices[i].p, &pModel->vertices[i].p, &delta);
    }
    SetModelForUpdate(pModel);
}

// FUNCTION: CARMA2_HW 0x0043c0e0
// FUNCTION: CARMA2_SW 0x0043c130
// FUNCTION: CARMA2_CHEAT 0x0043c330
void C2_HOOK_FASTCALL ARApplyFlap(br_actor* pActor, br_angle pAngle) {
    tUser_crush_data* user;
    tUser_crush_data* parent_user;
    br_model* parent_model;
    tCar_crush_flap_data* flap;
    const br_vector3* hinge;
    br_vector3 axis;

    user = pActor->user;
    if (user == NULL || user->crush_data == NULL) {
        return;
    }
    flap = user->crush_data->flap_data;
    if (flap == NULL) {
        return;
    }
    flap->field_0x4 = (tU16)(flap->field_0x4 + pAngle);
    hinge = &user->models[0]->vertices[flap->hinge0].p;
    BrVector3Sub(&axis, &user->models[0]->vertices[flap->hinge1].p, hinge);
    BrVector3Normalise(&axis, &axis);
    BrMatrix34Translate(&pActor->t.t.mat,
        -hinge->v[0],
        -hinge->v[1],
        -hinge->v[2]);
    BrMatrix34PostRotate(&pActor->t.t.mat, flap->field_0x4, &axis);
    parent_user = (tUser_crush_data*)pActor->parent->user;
    parent_model = parent_user->models[0];
    BrMatrix34PostTranslate(&pActor->t.t.mat,
        parent_model->vertices[flap->field_0xc].p.v[0],
        parent_model->vertices[flap->field_0xc].p.v[1],
        parent_model->vertices[flap->field_0xc].p.v[2]);
}

// FUNCTION: CARMA2_HW 0x0043c240
// FUNCTION: CARMA2_SW 0x0043c290
// FUNCTION: CARMA2_CHEAT 0x0043c490
void C2_HOOK_FASTCALL ARApplySplitWeld(tCar_spec* pCar, const br_vector4* pPlane) {
    tCar_crush_spec* car_crush;
    tUser_crush_data* user_crush;
    br_model** split_models;
    br_model* dummy;
    br_model* temp;
    br_vector4 plane;
    int i;

    BrVector4Copy(&plane, pPlane);
    car_crush = pCar->car_crush_spec;
    user_crush = pCar->car_model_actor->user;
    split_models = car_crush->field_0x4c4;
    plane.v[3] -= plane.v[0] * pCar->car_model_actor->t.t.mat.m[3][0] + plane.v[1] * pCar->car_model_actor->t.t.mat.m[3][1] + plane.v[2] * pCar->car_model_actor->t.t.mat.m[3][2];
    SplitModel(user_crush->models[0], &split_models[0], &car_crush->model_actor->model, &plane, 0);
    for (i = 1; i < pCar->count_detail_levels; i++) {
        if (user_crush->models[i] != NULL) {
            SplitModel(user_crush->models[i], &split_models[i], &dummy, &plane, 1);
        }
    }
    for (i = 0; i < pCar->count_detail_levels; i++) {
        temp = user_crush->models[i];
        user_crush->models[i] = split_models[i];
        split_models[i] = temp;
    }
    pCar->car_model_actor->model = user_crush->models[0];
    DRActorEnumRecurse(pCar->car_model_actor, MakeCarModelsMaterialsDoubleSided, pCar);
    MakeModelMaterialsDoubleSided(car_crush->model_actor->model);
}

// FUNCTION: CARMA2_HW 0x0043c3d0
// FUNCTION: CARMA2_SW 0x0043c420
// FUNCTION: CARMA2_CHEAT 0x0043c620
void C2_HOOK_FASTCALL ARUndoSplitWeld(tCar_spec* pCar) {
    tCar_crush_spec* car_crush;
    tUser_crush_data* user_crush;
    int i;

    car_crush = pCar->car_crush_spec;
    user_crush = pCar->car_model_actor->user;
    for (i = 0; i < pCar->count_detail_levels; i++) {
        if (user_crush->models[i] != NULL) {
            BrModelFree(BrModelRemove(user_crush->models[i]));
            user_crush->models[i] = car_crush->field_0x4c4[i];
        }
    }
    pCar->car_model_actor->model = user_crush->models[0];
    BrModelFree(BrModelRemove(car_crush->model_actor->model));
    DRActorEnumRecurse(pCar->car_model_actor, MakeCarModelsMaterialsSingleSided, pCar);
}

// ReceivedCrush

// FUNCTION: CARMA2_HW 0x0043cac0
// FUNCTION: CARMA2_SW 0x0043cb10
// FUNCTION: CARMA2_CHEAT 0x0043cd20
intptr_t C2_HOOK_CDECL FindBitWithID(br_actor* pActor, void* pContext) {
    tFindBitWithID_context* context;
    tUser_crush_data* user_crush;

    context = pContext;
    user_crush = pActor->user;
    if (user_crush != NULL && user_crush->crush_data != NULL && user_crush->crush_data->id == context->id) {
        context->actor = pActor;
        return 1;
    } else {
        return 0;
    }
}

inline br_actor* C2_HOOK_FASTCALL AttachedBitFromID(tCar_spec* pCar, tU8 pID) {
    tFindBitWithID_context context;

    context.id = pID;
    context.actor = NULL;
    if (DRActorEnumRecurse(pCar->car_model_actor, FindBitWithID, &context) != 0) {
        return context.actor;
    } else {
        return NULL;
    }
}

// FUNCTION: CARMA2_HW 0x0043c940
// FUNCTION: CARMA2_SW 0x0043c990
// FUNCTION: CARMA2_CHEAT 0x0043cba0
void C2_HOOK_FASTCALL ReceivedSemiDetachBit(tNet_message_chunk* pContents) {
    tCar_spec* car;
    br_actor* actor;
    int i;

    if (gCount_net_crush_semi_detach_bit_list == REC2_ASIZE(gNet_crush_semi_detach_bit_list)) {
        return;
    }
    car = NetCarFromPlayerID(pContents->semi_detach_bit.player);
    if (car == NULL) {
        return;
    }
    actor = AttachedBitFromID(car, pContents->semi_detach_bit.id);
    if (actor == NULL) {
        return;
    }
    for (i = 0; i < gCount_net_crush_semi_detach_bit_list; i++) {
        if (gNet_crush_semi_detach_bit_list[i].actor == actor) {
            return;
        }
    }
    gNet_crush_semi_detach_bit_list[gCount_net_crush_semi_detach_bit_list].car = car;
    gNet_crush_semi_detach_bit_list[gCount_net_crush_semi_detach_bit_list].actor = actor;
    gNet_crush_semi_detach_bit_list[gCount_net_crush_semi_detach_bit_list].time = pContents->semi_detach_bit.time;
    ExpandVector3(&gNet_crush_semi_detach_bit_list[gCount_net_crush_semi_detach_bit_list].point_1, &pContents->semi_detach_bit.point_1, -10.0f, 10.0f);
    ExpandVector3(&gNet_crush_semi_detach_bit_list[gCount_net_crush_semi_detach_bit_list].bounds.min, &pContents->semi_detach_bit.bounds_min, -10.0f, 10.0f);
    ExpandVector3(&gNet_crush_semi_detach_bit_list[gCount_net_crush_semi_detach_bit_list].bounds.max, &pContents->semi_detach_bit.bounds_max, -10.0f, 10.0f);
    ExpandVector3(&gNet_crush_semi_detach_bit_list[gCount_net_crush_semi_detach_bit_list].point_2, &pContents->semi_detach_bit.point_2, -10.0f, 10.0f);
    ExpandVector3(&gNet_crush_semi_detach_bit_list[gCount_net_crush_semi_detach_bit_list].point_3, &pContents->semi_detach_bit.point_3, -10.0f, 10.0f);
    gNet_crush_semi_detach_bit_list[gCount_net_crush_semi_detach_bit_list].value = DRU16ToScalar(pContents->semi_detach_bit.value, 0.0f, 40.0f);
    gCount_net_crush_semi_detach_bit_list += 1;
}

// FUNCTION: CARMA2_HW 0x0043caf0
// FUNCTION: CARMA2_SW 0x0043cb40
// FUNCTION: CARMA2_CHEAT 0x0043cd50
void C2_HOOK_FASTCALL ReceivedDetachBit(tNet_message_chunk* pContents) {
    tCar_spec* car;
    br_actor* actor;
    int i;

    if (gCount_net_crush_detach_list == REC2_ASIZE(gNet_crush_detach_list)) {
        return;
    }
    car = NetCarFromPlayerID(pContents->detach_bit.player);
    if (car == NULL) {
        return;
    }
    actor = AttachedBitFromID(car, pContents->detach_bit.id);
    if (actor == NULL) {
        return;
    }
    for (i = 0; i < gCount_net_crush_detach_list; i++) {
        if (gNet_crush_detach_list[i].actor == actor) {
            return;
        }
    }
    gNet_crush_detach_list[gCount_net_crush_detach_list].car = car;
    gNet_crush_detach_list[gCount_net_crush_detach_list].actor = actor;
    gNet_crush_detach_list[gCount_net_crush_detach_list].time = pContents->detach_bit.time;
    ExpandVector3(&gNet_crush_detach_list[gCount_net_crush_detach_list].bounds.min, &pContents->detach_bit.bounds_min, -10.0f, 10.0f);
    ExpandVector3(&gNet_crush_detach_list[gCount_net_crush_detach_list].bounds.max, &pContents->detach_bit.bounds_max, -10.0f, 10.0f);
    gCount_net_crush_detach_list += 1;
}

inline tPhysics_object* C2_HOOK_FASTCALL SemiDetachedBitObjectFromID(tCar_spec* pCar, tU8 pID) {
    tCar_crush_spec* crush_spec;
    tPhysics_object* object;
    int i;

    crush_spec = pCar->car_crush_spec;
    if (crush_spec != NULL) {
        for (i = 0; i < crush_spec->field_0x270; i++) {
            object = crush_spec->field_0x274[i].field_0x8;
            if (object->uid == pID) {
                return object;
            }
        }
    }
    return NULL;
}

// FUNCTION: CARMA2_HW 0x0043cbd0
// FUNCTION: CARMA2_SW 0x0043cc20
// FUNCTION: CARMA2_CHEAT 0x0043ce30
void C2_HOOK_FASTCALL ReceivedFullyDetachBit(tNet_message_chunk* pContents) {
    tCar_spec* car;
    tPhysics_object* object;
    br_actor* actor;
    int i;
    int unused;
    br_vector3 p1;
    br_vector3 p2;
    br_vector3 p3;
    br_bounds3 bounds;

    if (gCount_net_crush_full_detach_bit_list == REC2_ASIZE(gNet_crush_full_detach_bit_list)) {
        return;
    }
    car = NetCarFromPlayerID(pContents->fully_detach_bit.player);
    if (car == NULL) {
        return;
    }
    object = SemiDetachedBitObjectFromID(car, pContents->fully_detach_bit.id);
    if (object == NULL) {
        actor = AttachedBitFromID(car, pContents->fully_detach_bit.id);
        if (actor == NULL) {
            return;
        }
        ExpandVector3(&p1, &pContents->fully_detach_bit.point_1, -10.0f, 10.0f);
        ExpandVector3(&p2, &pContents->fully_detach_bit.point_2, -10.0f, 10.0f);
        ExpandVector3(&p3, &pContents->fully_detach_bit.point_3, -10.0f, 10.0f);
        ExpandVector3(&bounds.min, &pContents->fully_detach_bit.bounds_min, -10.0f, 10.0f);
        ExpandVector3(&bounds.max, &pContents->fully_detach_bit.bounds_max, -10.0f, 10.0f);
        object = SemiDetachBit(car, actor, 0.0f, &unused, &p1, &bounds, &p2, &p3);
        if (object == NULL) {
            return;
        }
    }
    for (i = 0; i < gCount_net_crush_full_detach_bit_list; i++) {
        if (gNet_crush_full_detach_bit_list[i].object == object) {
            return;
        }
    }
    gNet_crush_full_detach_bit_list[gCount_net_crush_full_detach_bit_list].car = car;
    gNet_crush_full_detach_bit_list[gCount_net_crush_full_detach_bit_list].object = object;
    gNet_crush_full_detach_bit_list[gCount_net_crush_full_detach_bit_list].time = pContents->fully_detach_bit.time;
    gCount_net_crush_full_detach_bit_list += 1;
}

inline br_actor* C2_HOOK_FASTCALL DetachedBitFromID(tCar_spec* pCar, tU8 pID) {
    tCar_crush_spec* crush_spec;
    int i;

    crush_spec = pCar->car_crush_spec;
    if (crush_spec != NULL) {
        for (i = 0; i < crush_spec->field_0x2b0; i++) {
            if (crush_spec->field_0x2b4[i].field_0x8->uid == pID) {
                return crush_spec->field_0x2b4[i].field_0x0;
            }
        }
    }
    return NULL;
}

inline br_actor* C2_HOOK_FASTCALL SemiDetachedBitFromID(tCar_spec* pCar, tU8 pID) {
    tCar_crush_spec* crush_spec;
    int i;

    crush_spec = pCar->car_crush_spec;
    if (crush_spec != NULL) {
        for (i = 0; i < crush_spec->field_0x270; i++) {
            if (crush_spec->field_0x274[i].field_0x8->uid == pID) {
                return crush_spec->field_0x274[i].field_0x0;
            }
        }
    }
    return NULL;
}

// FUNCTION: CARMA2_HW 0x0043cd60
// FUNCTION: CARMA2_SW 0x0043cdb0
// FUNCTION: CARMA2_CHEAT 0x0043cfc0
void C2_HOOK_FASTCALL ReceivedReAttachBit(tNet_message_chunk* pContents) {
    tCar_spec* car;
    br_actor* actor;
    int i;

    if (gCount_net_crush_reattach_bit_list == REC2_ASIZE(gNet_crush_reattach_bit_list)) {
        return;
    }
    car = NetCarFromPlayerID(pContents->reattach_bit.player);
    if (car == NULL) {
        return;
    }
    actor = DetachedBitFromID(car, pContents->reattach_bit.uid);
    if (actor == NULL) {
        actor = SemiDetachedBitFromID(car, pContents->reattach_bit.uid);
        if (actor == NULL) {
            return;
        }
    }
    for (i = 0; i < gCount_net_crush_reattach_bit_list; i++) {
        if (gNet_crush_reattach_bit_list[i].actor == actor) {
            return;
        }
    }
    gNet_crush_reattach_bit_list[gCount_net_crush_reattach_bit_list].car = car;
    gNet_crush_reattach_bit_list[gCount_net_crush_reattach_bit_list].actor = actor;
    gNet_crush_reattach_bit_list[gCount_net_crush_reattach_bit_list].time = pContents->reattach_bit.time;
    gCount_net_crush_reattach_bit_list += 1;
}

// FUNCTION: CARMA2_HW 0x0043ce60
// FUNCTION: CARMA2_SW 0x0043ceb0
// FUNCTION: CARMA2_CHEAT 0x0043d0c0
void C2_HOOK_FASTCALL ReceivedReAttachAllBits(tNet_message_chunk* pContents) {
    tCar_spec* car;

    if (gCount_net_crush_reattach_bit_list == REC2_ASIZE(gNet_crush_reattach_bit_list)) {
        return;
    }
    car = NetCarFromPlayerID(pContents->reattach_all_bits.player);
    if (car == NULL) {
        return;
    }
    gNet_crush_reattach_bit_list[gCount_net_crush_reattach_bit_list].car = car;
    gNet_crush_reattach_bit_list[gCount_net_crush_reattach_bit_list].actor = NULL;
    gNet_crush_reattach_bit_list[gCount_net_crush_reattach_bit_list].time = pContents->reattach_all_bits.time;
    gCount_net_crush_reattach_bit_list += 1;
}

// FUNCTION: CARMA2_HW 0x0043ceb0
// FUNCTION: CARMA2_SW 0x0043cf00
// FUNCTION: CARMA2_CHEAT 0x0043d110
void C2_HOOK_FASTCALL DoQueuedNetDetaching(void) {
    int i;
    int j;
    int new_count;
    int keep;
    int found;
    tCar_spec* car;
    tCar_crush_spec* car_crush;
    br_actor* actor;

    new_count = 0;
    for (i = 0; i < gCount_net_crush_semi_detach_bit_list; i++) {
        keep = 1;
        if (gNet_crush_semi_detach_bit_list[i].time <= gPHIL_last_physics_tick) {
            SemiDetachBit(gNet_crush_semi_detach_bit_list[i].car,
                gNet_crush_semi_detach_bit_list[i].actor,
                gNet_crush_semi_detach_bit_list[i].value,
                &keep,
                &gNet_crush_semi_detach_bit_list[i].point_1,
                &gNet_crush_semi_detach_bit_list[i].bounds,
                &gNet_crush_semi_detach_bit_list[i].point_2,
                &gNet_crush_semi_detach_bit_list[i].point_3);
        }
        if (keep) {
            if (new_count != i) {
                gNet_crush_semi_detach_bit_list[new_count] = gNet_crush_semi_detach_bit_list[i];
            }
            new_count++;
        }
    }
    gCount_net_crush_semi_detach_bit_list = new_count;

    new_count = 0;
    for (i = 0; i < gCount_net_crush_detach_list; i++) {
        if (gNet_crush_detach_list[i].time > gPHIL_last_physics_tick) {
            if (new_count != i) {
                gNet_crush_detach_list[new_count] = gNet_crush_detach_list[i];
            }
            new_count++;
        } else {
            DetachBit(gNet_crush_detach_list[i].car, gNet_crush_detach_list[i].actor, &gNet_crush_detach_list[i].bounds);
        }
    }
    gCount_net_crush_detach_list = new_count;

    new_count = 0;
    for (i = 0; i < gCount_net_crush_full_detach_bit_list; i++) {
        if (gNet_crush_full_detach_bit_list[i].time > gPHIL_last_physics_tick) {
            if (new_count != i) {
                gNet_crush_full_detach_bit_list[new_count] = gNet_crush_full_detach_bit_list[i];
            }
            new_count++;
        } else {
            FullyDetachBit(gNet_crush_full_detach_bit_list[i].car, gNet_crush_full_detach_bit_list[i].object);
            MungeDetachLists(gNet_crush_full_detach_bit_list[i].car->car_crush_spec);
        }
    }
    gCount_net_crush_full_detach_bit_list = new_count;

    new_count = 0;
    for (i = 0; i < gCount_net_crush_reattach_bit_list; i++) {
        if (gNet_crush_reattach_bit_list[i].time > gPHIL_last_physics_tick) {
            if (new_count != i) {
                gNet_crush_reattach_bit_list[new_count] = gNet_crush_reattach_bit_list[i];
            }
            new_count++;
        } else {
            car = gNet_crush_reattach_bit_list[i].car;
            actor = gNet_crush_reattach_bit_list[i].actor;
            found = 0;
            car_crush = car->car_crush_spec;
            if (actor == NULL) {
                for (j = 0; j < car_crush->field_0x2b0; j++) {
                    ReAttachBit(car, car_crush->field_0x2b4[j].field_0x4, car_crush->field_0x2b4[j].field_0x0, NULL);
                }
                car_crush->field_0x2b0 = 0;
                for (j = 0; j < car_crush->field_0x270; j++) {
                    ReAttachBit(car, car_crush->field_0x274[j].field_0x4, car_crush->field_0x274[j].field_0x0, car_crush->field_0x274[j].field_0x8);
                }
                car_crush->field_0x270 = 0;
            } else {
                for (j = 0; j < car_crush->field_0x2b0; j++) {
                    if (car_crush->field_0x2b4[j].field_0x0 == actor) {
                        ReAttachBit(car, car_crush->field_0x2b4[j].field_0x4, actor, NULL);
                        MungeDetachLists(car_crush);
                        found = 1;
                    }
                }
                if (!found) {
                    for (j = 0; j < car_crush->field_0x270; j++) {
                        if (car_crush->field_0x274[j].field_0x0 == actor) {
                            ReAttachBit(car, car_crush->field_0x274[j].field_0x4, actor, car_crush->field_0x274[j].field_0x8);
                            MungeDetachLists(car_crush);
                            break;
                        }
                    }
                }
            }
        }
    }
    gCount_net_crush_reattach_bit_list = new_count;
}

// DBNonCarOwner

// SendDBNonCar

// ReceivedDBNonCar

// SendAllDBNonCars

// ReceivedDBNonCarPosition

// FUNCTION: CARMA2_HW 0x0043d670
// FUNCTION: CARMA2_SW 0x0043d6c0
// FUNCTION: CARMA2_CHEAT 0x0043d8f0
void C2_HOOK_FASTCALL ReceivedToggleFlaps(tNet_message_chunk* pContents) {
    tCar_spec* car;

    car = NetCarFromPlayerID(pContents->toggle_doors.id);
    if (car != NULL) {
        PhysicsObjectRecurse(car->collision_info, ToggleFlapsCB, car);
    }
}

// SHNonCarOwner

// SendSHNonCar

// SendAllSHNonCars

// ReceivedSHNonCar

// FUNCTION: CARMA2_HW 0x0043d900
// FUNCTION: CARMA2_SW 0x0043d950
// FUNCTION: CARMA2_CHEAT 0x0043dbb0
int C2_HOOK_FASTCALL GetNetShapeDataLengthFromShape(tCar_spec* pCar) {
    int i;
    int count;
    int length;
    tPhysics_shape* shape;

    C2_HOOK_BUG_ON(sizeof(tCompressed_vector3) != 6);

    if (pCar->car_crush_spec->field_0x4b8) {
        length = sizeof(tU8);
        for (shape = pCar->collision_info->shape; shape != NULL; shape = shape->common.next) {
            if (shape->common.type == kCollisionShapeType_Polyhedron || shape->common.type == kCollisionShapeType_Wireframe_Polyhedron) {
                length += sizeof(tU8) + shape->polyhedron.polyhedron.count_points * sizeof(tCompressed_vector3);
            }
        }
        return length;
    } else {
        count = 0;
        for (i = 0; i < pCar->car_crush_spec->count_shapes; i++) {
            count += pCar->car_crush_spec->field_0x4[i].count_points;
        }
        return sizeof(tU8) + count * sizeof(tCompressed_vector3);
    }
}

// FUNCTION: CARMA2_HW 0x0043d960
// FUNCTION: CARMA2_SW 0x0043d9b0
// FUNCTION: CARMA2_CHEAT 0x0043dc10
int C2_HOOK_FASTCALL GetNetShapeDataLengthFromData(tU8* pData) {
    tU8 count_points;
    int count_packets;
    int total_size;
    int i;

    count_points = *pData++;
    if (count_points <= 4) {
        count_packets = count_points;
        total_size = 1;
        for (i = 0; i < count_packets; i++) {
            count_points = *pData;
            total_size += 1 + count_points * sizeof(tCompressed_vector3);
            pData += 1 + count_points * sizeof(tCompressed_vector3);
        }
        return total_size;
    } else {
        return count_points * 6 + 1;
    }
}

// FUNCTION: CARMA2_HW 0x0043d9c0
// FUNCTION: CARMA2_SW 0x0043da10
// FUNCTION: CARMA2_CHEAT 0x0043dc70
void C2_HOOK_FASTCALL EncodeNetShapeData(tU8* pData, tCar_spec* pCar) {
    int i;
    int j;
    int count;
    tCar_crush_shape_info* shape_info;
    tPhysics_shape* shape;
    br_vector3* point;

    C2_HOOK_BUG_ON(sizeof(tCompressed_vector3) != 6);

    if (pCar->car_crush_spec->field_0x4b8) {
        count = 0;
        for (shape = pCar->collision_info->shape; shape != NULL; shape = shape->common.next) {
            if (shape->common.type == kCollisionShapeType_Polyhedron || shape->common.type == kCollisionShapeType_Wireframe_Polyhedron) {
                count++;
            }
        }
        *pData++ = (tU8)count;
        for (shape = pCar->collision_info->shape; shape != NULL; shape = shape->common.next) {
            if (shape->common.type == kCollisionShapeType_Polyhedron || shape->common.type == kCollisionShapeType_Wireframe_Polyhedron) {
                *pData = (tU8)shape->polyhedron.polyhedron.count_points;
                pData++;
                for (j = 0; j < shape->polyhedron.polyhedron.count_points; j++) {
                    point = shape->polyhedron.polyhedron.points;
                    point += j;
                    CompressVector3((tCompressed_vector3*)pData, point, -2.5f, 2.5f);
                    pData += sizeof(tCompressed_vector3);
                }
            }
        }
    } else {
        count = 0;
        for (i = 0; i < pCar->car_crush_spec->count_shapes; i++) {
            count += pCar->car_crush_spec->field_0x4[i].count_points;
        }
        *pData++ = (tU8)count;
        for (i = 0; i < pCar->car_crush_spec->count_shapes; i++) {
            shape_info = &pCar->car_crush_spec->field_0x4[i];
            for (j = 0; j < shape_info->count_points; j++) {
                CompressVector3((tCompressed_vector3*)pData, &shape_info->field_0x18[j].field_0xc, -2.5f, 2.5f);
                pData += sizeof(tCompressed_vector3);
            }
        }
    }
}

// DecodeNetShapeData

// CopyBendInMessage

// Vector4Equal

// FUNCTION: CARMA2_HW 0x0043deb0
// FUNCTION: CARMA2_SW 0x0043df00
// FUNCTION: CARMA2_CHEAT 0x0043e160
void C2_HOOK_FASTCALL CompressPlane(tCompressed_vector4* pDest, const br_vector4* pSrc) {

    CompressVector3((tCompressed_vector3*)pDest, (const br_vector3*)pSrc, -1.0f, 1.0f);
    pDest->v[3] = DRScalarToU16(pSrc->v[3], -2.5f, 2.5f);
}

// FUNCTION: CARMA2_HW 0x0043dee0
// FUNCTION: CARMA2_SW 0x0043df30
// FUNCTION: CARMA2_CHEAT 0x0043e190
void C2_HOOK_FASTCALL ExpandPlane(br_vector4* pDest, const tCompressed_vector4* pSrc) {

    ExpandVector3((br_vector3*)pDest, (const tCompressed_vector3*)pSrc, -1.0f, 1.0f);
    pDest->v[3] = DRU16ToScalar(pSrc->v[3], -2.5f, 2.5f);
}

// CopySplitInMessage

// FUNCTION: CARMA2_HW 0x0043dfd0
// FUNCTION: CARMA2_SW 0x0043e020
// FUNCTION: CARMA2_CHEAT 0x0043e280
void C2_HOOK_FASTCALL SetAllShapeStatusFlags(tCar_crush_network_shapes* pShapes) {
    int i;

    if (pShapes == NULL) {
        return;
    }
    for (i = 0; i < (int)REC2_ASIZE(pShapes->items); i++) {
        if (pShapes->items[i].network_id != 0) {
            pShapes->items[i].field_0x4 = 1;
        }
    }
}
