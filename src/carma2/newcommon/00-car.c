/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "00-car.h"

#include "01-network.h"
#include "02-init.h"
#include "04-netgame.h"
#include "10-loading2.h"
#include "13-crush1.h"
#include "15-displays.h"
#include "17-world2.h"
#include "18-graphics2.h"
#include "20-skidmark.h"
#include "22-replay.h"
#include "23-piping.h"
#include "27-powerup.h"
#include "29-raycast.h"
#include "30-opponent.h"
#include "32-spark.h"
#include "34-finteray.h"
#include "37-brucetrk.h"
#include "41-utility.h"
#include "49-physics.h"
#include "51-smash.h"
#include "53-controls.h"
#include "55-volume.h"
#include "57-drone.h"
#include "58-crush2.h"
#include "59-camera.h"
#include "60-phil.h"
#include "61-pedestrn-phys.h"
#include "joystick.h"
#include "69-sound.h"
#include "brender/brender.h"
#include "globvars.h"
#include "globvrkm.h"
#include "globvrpb.h"
#include "platform.h"

#include "c2_math.h"
#include "c2_stdio.h"
#include "c2_string.h"
#include "rec2_macros.h"

#include <limits.h>
#include <math.h>

// GLOBAL: CARMA2_HW 0x0079eda0
// GLOBAL: CARMA2_SW 0x00795340
// GLOBAL: CARMA2_CHEAT 0x007a6440
tNon_car_spec* gActive_non_car_list[99];

// GLOBAL: CARMA2_HW 0x0067935c
// GLOBAL: CARMA2_SW 0x00673acc
// GLOBAL: CARMA2_CHEAT 0x00680c0c
int gLast_crunch_vol;

// GLOBAL: CARMA2_HW 0x0058f680
// GLOBAL: CARMA2_SW 0x0058a680
// GLOBAL: CARMA2_CHEAT 0x00594710
int gMetal_crunch_sound_id[5] = { 5000, 5001, 5002, 5003, 5004 };

// GLOBAL: CARMA2_HW 0x0058f698
// GLOBAL: CARMA2_SW 0x0058a698
// GLOBAL: CARMA2_CHEAT 0x00594728
int gMetal_scrape_sound_id[3] = { 5010, 5011, 5012 };

// GLOBAL: CARMA2_HW 0x0058f6a8
// GLOBAL: CARMA2_SW 0x0058a6a8
// GLOBAL: CARMA2_CHEAT 0x00594738
float gFLOAT_0058f6a8 = 0.2f;

// GLOBAL: CARMA2_HW 0x0067939c
// GLOBAL: CARMA2_SW 0x00673b0c
// GLOBAL: CARMA2_CHEAT 0x00680c4c
int gTesting_car_for_sensible_place;

// GLOBAL: CARMA2_HW 0x00763500
// GLOBAL: CARMA2_SW 0x00759a60
// GLOBAL: CARMA2_CHEAT 0x0076aba0
int gCunning_stunt_bonus[3];

// GLOBAL: CARMA2_HW 0x0074d1c0
// GLOBAL: CARMA2_SW 0x00743720
// GLOBAL: CARMA2_CHEAT 0x00754860
float gArmour_starting_value[100];

// GLOBAL: CARMA2_HW 0x00761f5c
// GLOBAL: CARMA2_SW 0x007584bc
// GLOBAL: CARMA2_CHEAT 0x007695fc
int gExplosion_sound_id;

// GLOBAL: CARMA2_HW 0x00761f60
// GLOBAL: CARMA2_SW 0x007584c0
// GLOBAL: CARMA2_CHEAT 0x00769600
float gPower_starting_value[100];

// GLOBAL: CARMA2_HW 0x00761d40
// GLOBAL: CARMA2_SW 0x007582a0
// GLOBAL: CARMA2_CHEAT 0x007693e0
float gOffensive_starting_value[100];

// GLOBAL: CARMA2_HW 0x0075ba20
// GLOBAL: CARMA2_SW 0x00751f80
// GLOBAL: CARMA2_CHEAT 0x007630c0
tFloat_bunch_info gCar_softness;

// GLOBAL: CARMA2_HW 0x0074d600
// GLOBAL: CARMA2_SW 0x00743b60
// GLOBAL: CARMA2_CHEAT 0x00754ca0
tFloat_bunch_info gCar_car_damage_multiplier;

// GLOBAL: CARMA2_HW 0x0068b8d0
// GLOBAL: CARMA2_SW 0x00685e30
// GLOBAL: CARMA2_CHEAT 0x00693178
br_vector3 gZero_v__car;  // FIXME: make const?

// GLOBAL: CARMA2_HW 0x006793a0
// GLOBAL: CARMA2_SW 0x00673b10
int gFreeze_mechanics;

// GLOBAL: CARMA2_HW 0x006793dc
// GLOBAL: CARMA2_SW 0x00673b4c
// GLOBAL: CARMA2_CHEAT 0x00680c8c
int gNum_active_non_cars;

// GLOBAL: CARMA2_HW 0x006793d0
// GLOBAL: CARMA2_SW 0x00673b40
int gEliminate_faces;

// GLOBAL: CARMA2_HW 0x00679364
// GLOBAL: CARMA2_SW 0x00673ad4
// GLOBAL: CARMA2_CHEAT 0x00680c14
int gIn_the_sea;

// GLOBAL: CARMA2_HW 0x0065d010
// GLOBAL: CARMA2_SW 0x00657948
// GLOBAL: CARMA2_CHEAT 0x006646cc
int gFace_num__car = 1;

// GLOBAL: CARMA2_HW 0x00744820
// GLOBAL: CARMA2_SW 0x0073b2e0
// GLOBAL: CARMA2_CHEAT 0x0074bec0
tFace_ref gFace_list__car[300];

// GLOBAL: CARMA2_HW 0x00679360
// GLOBAL: CARMA2_SW 0x00673ad0
// GLOBAL: CARMA2_CHEAT 0x00680c10
br_scalar gMin_world_y;

// GLOBAL: CARMA2_HW 0x006793e4
// GLOBAL: CARMA2_SW 0x00673b54
// GLOBAL: CARMA2_CHEAT 0x00680c94
tPhysics_object* gUnknown_car_collision_info;

// GLOBAL: CARMA2_HW 0x006793d4
// GLOBAL: CARMA2_SW 0x00673b44
int gDouble_pling_water;

// GLOBAL: CARMA2_HW 0x0079ed88
// GLOBAL: CARMA2_SW 0x00795328
int gDrivable_on_count;

// GLOBAL: CARMA2_HW 0x0079ecc0
// GLOBAL: CARMA2_SW 0x00795260
tPhysics_object* gDrivable_on_list[50];

// GLOBAL: CARMA2_HW 0x00679390
br_vector3 gCar_to_view_original_v;

// FUNCTION: CARMA2_HW 0x00413cc0
// FUNCTION: CARMA2_SW 0x00413cf0
// FUNCTION: CARMA2_CHEAT 0x00413f20
void C2_HOOK_FASTCALL DamageUnit(tCar_spec* pCar, tDamage_type pUnit_type, int pDamage_amount) {
    tDamage_unit* the_damage;

    if (pDamage_amount <= 0) {
        return;
    }
    the_damage = &pCar->damage_units[pUnit_type];
    the_damage->damage_level += pDamage_amount;
    if (the_damage->damage_level >= 100) {
        the_damage->damage_level = 99;
    }
}

// FUNCTION: CARMA2_HW 0x00413d00
// FUNCTION: CARMA2_SW 0x00413d30
// FUNCTION: CARMA2_CHEAT 0x00413f60
void C2_HOOK_FASTCALL DamageEngine(int pDamage_amount) {
    DamageUnit(&gProgram_state.current_car, eDamage_engine, pDamage_amount);
    SortOutSmoke(&gProgram_state.current_car);
}

// FUNCTION: CARMA2_HW 0x00413d30
// FUNCTION: CARMA2_SW 0x00413d60
// FUNCTION: CARMA2_CHEAT 0x00413f90
void C2_HOOK_FASTCALL DamageTrans(int pAmount) {
    DamageUnit(&gProgram_state.current_car, eDamage_transmission, pAmount);
    SortOutSmoke(&gProgram_state.current_car);
}

// FUNCTION: CARMA2_HW 0x00413d60
// FUNCTION: CARMA2_SW 0x00413d90
// FUNCTION: CARMA2_CHEAT 0x00413fc0
void C2_HOOK_FASTCALL DamageSteering(int pDamage_amount) {
    DamageUnit(&gProgram_state.current_car, eDamage_steering, pDamage_amount);
    SortOutSmoke(&gProgram_state.current_car);
}

// FUNCTION: CARMA2_HW 0x00413d90
// FUNCTION: CARMA2_SW 0x00413dc0
// FUNCTION: CARMA2_CHEAT 0x00413ff0
void C2_HOOK_FASTCALL DamageLFWheel(int pDamage_amount) {
    DamageUnit(&gProgram_state.current_car, eDamage_lf_wheel, pDamage_amount);
    SortOutSmoke(&gProgram_state.current_car);
}

// FUNCTION: CARMA2_HW 0x00413dc0
// FUNCTION: CARMA2_SW 0x00413df0
// FUNCTION: CARMA2_CHEAT 0x00414020
void C2_HOOK_FASTCALL DamageLFBrake(int pDamage_amount) {
    DamageUnit(&gProgram_state.current_car, eDamage_lf_brake, pDamage_amount);
    SortOutSmoke(&gProgram_state.current_car);
}

// FUNCTION: CARMA2_HW 0x00413df0
// FUNCTION: CARMA2_SW 0x00413e20
// FUNCTION: CARMA2_CHEAT 0x00414050
void C2_HOOK_FASTCALL DamageLRBrake(int pDamage_amount) {
    DamageUnit(&gProgram_state.current_car, eDamage_lr_brake, pDamage_amount);
    SortOutSmoke(&gProgram_state.current_car);
}

// FUNCTION: CARMA2_HW 0x00413e20
// FUNCTION: CARMA2_SW 0x00413e50
// FUNCTION: CARMA2_CHEAT 0x00414080
void C2_HOOK_FASTCALL DamageLRWheel(int pDamage_amount) {
    DamageUnit(&gProgram_state.current_car, eDamage_lr_wheel, pDamage_amount);
    SortOutSmoke(&gProgram_state.current_car);
}

// FUNCTION: CARMA2_HW 0x00413e50
// FUNCTION: CARMA2_SW 0x00413e80
// FUNCTION: CARMA2_CHEAT 0x004140b0
void C2_HOOK_FASTCALL DamageRFWheel(int pDamage_amount) {
    DamageUnit(&gProgram_state.current_car, eDamage_rf_wheel, pDamage_amount);
    SortOutSmoke(&gProgram_state.current_car);
}

// FUNCTION: CARMA2_HW 0x00413e80
// FUNCTION: CARMA2_SW 0x00413eb0
// FUNCTION: CARMA2_CHEAT 0x004140e0
void C2_HOOK_FASTCALL DamageRFBrake(int pDamage_amount) {
    DamageUnit(&gProgram_state.current_car, eDamage_rf_brake, pDamage_amount);
    SortOutSmoke(&gProgram_state.current_car);
}

// FUNCTION: CARMA2_HW 0x00413eb0
// FUNCTION: CARMA2_SW 0x00413ee0
// FUNCTION: CARMA2_CHEAT 0x00414110
void C2_HOOK_FASTCALL DamageRRBrake(int pDamage_amount) {
    DamageUnit(&gProgram_state.current_car, eDamage_rr_brake, pDamage_amount);
    SortOutSmoke(&gProgram_state.current_car);
}

// FUNCTION: CARMA2_HW 0x00413ee0
// FUNCTION: CARMA2_SW 0x00413f10
// FUNCTION: CARMA2_CHEAT 0x00414140
void C2_HOOK_FASTCALL DamageRRWheel(int pDamage_amount) {
    DamageUnit(&gProgram_state.current_car, eDamage_rr_wheel, pDamage_amount);
    SortOutSmoke(&gProgram_state.current_car);
}

// FUNCTION: CARMA2_HW 0x00413f10
// FUNCTION: CARMA2_SW 0x00413f40
// FUNCTION: CARMA2_CHEAT 0x00414170
intptr_t C2_HOOK_CDECL SwitchCarModel(br_actor* pActor, void* pData) {

    if (pActor->user != NULL) {
        int* index = pData;
        tUser_crush_data* crush_data = pActor->user;
        br_model* model = crush_data->models[*index];

        if (model != NULL) {
            pActor->model = model;
            pActor->type = BR_ACTOR_MODEL;
            return 0;
        }
    }
    pActor->model = NULL;
    pActor->type = BR_ACTOR_NONE;
    return 0;
}

// FUNCTION: CARMA2_HW 0x00413f40
// FUNCTION: CARMA2_CHEAT 0x004141a0
void C2_HOOK_FASTCALL SwitchCarModels(tCar_spec* pCar, int pIndex) {
    DRActorEnumRecurse(pCar->car_model_actor, SwitchCarModel, &pIndex);
    pCar->field_0xe18 = pIndex;
}

// FUNCTION: CARMA2_HW 0x00413f70
// FUNCTION: CARMA2_SW 0x00413fa0
// FUNCTION: CARMA2_CHEAT 0x004141d0
void C2_HOOK_FASTCALL InitialiseCar2(tCar_spec* pCar, int pClear_disabled_flag) {
    int index;
    int j;
    br_matrix34 safe_position;
    tNet_game_player_info* net_player;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPhysics_object, field_0x261, 0x261);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPhysics_object, message_time, 0x268);
    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tPhysics_object, field_0x49c, 0x49c);

    PossibleService();
    if (pCar->disabled && pClear_disabled_flag) {
        if (gNet_mode == eNet_mode_none) {
            EnableCar(pCar);
        } else {
            net_player = NetPlayerFromCar(pCar);
            if (net_player->player_status == ePlayer_status_ready || net_player->player_status == ePlayer_status_racing) {
                EnableCar(pCar);
            }
        }
    }
    InitCarSkidStuff(pCar);
    pCar->car_model_actor->render_style = BR_RSTYLE_DEFAULT;
    SwitchCarModels(pCar, 0);
    pCar->collision_info->last_special_volume = NULL;
    pCar->collision_info->auto_special_volume = NULL;
    pCar->field_0xc8 = NULL;
    if (pCar != NULL && pCar->driver == eDriver_local_human) {
        ResetRecoveryVouchers();
    }
    BrVector3SetFloat(&pCar->collision_info->v, 0.0f, 0.0f, 0.0f);
    BrVector3SetFloat(&pCar->collision_info->omega, 0.0f, 0.0f, 0.0f);
    pCar->curvature = 0.0f;
    pCar->field_0x1260 = 0.0f;
    BrMatrix34Copy(&safe_position, &pCar->car_master_actor->t.t.mat);
    if (safe_position.m[3][0] > 500.0f) {
        BrVector3Sub((br_vector3*)safe_position.m[3], (br_vector3*)safe_position.m[3], &gInitial_position);
    }
    BrMatrix34Copy(&pCar->old_frame_mat, &safe_position);
    BrMatrix34Copy(&pCar->collision_info->transform_matrix, &safe_position);
    BrMatrix34ApplyP(&pCar->pos, &pCar->collision_info->cmpos, &pCar->collision_info->transform_matrix);
    for (j = 0; j < REC2_ASIZE(pCar->oldd); j++) {
        pCar->oldd[j] = pCar->ride_height;
    }
    pCar->gear = 0;
    pCar->revs = 0.0f;
    pCar->traction_control = 1;
    BrVector3Negate(&pCar->direction, (br_vector3*)pCar->car_master_actor->t.t.mat.m[2]);
    for (j = 0; j < REC2_ASIZE(pCar->last_safe_positions); j++) {
        BrMatrix34Copy(&pCar->last_safe_positions[j], &safe_position);
    }
    pCar->collision_info->field_0x261 = 0;
    pCar->collision_info->message_time = 0;
    pCar->dt = -1.0f;
    pCar->collision_info->field_0x49c = 1;
    pCar->time_to_recover = 0;
    pCar->repair_time  = 0;
    pCar->collision_info->water_d  = 10000.0f;

    switch (pCar->driver) {
    case eDriver_oppo:
        index = 0;
        for (j = 0; j < gCurrent_race.number_of_racers; j++) {
            if (gCurrent_race.opponent_list[j].car_spec != NULL
                    && gCurrent_race.opponent_list[j].car_spec->driver == eDriver_oppo) {
                if (pCar == gCurrent_race.opponent_list[j].car_spec) {
                    pCar->car_ID = (eVehicle_opponent << 8) + index;
                }
                index++;
            }
        }
        break;
    case eDriver_net_human:
        index = 0;
        for (j = 0; j < gCurrent_race.number_of_racers; j++) {
            if (gCurrent_race.opponent_list[j].car_spec != NULL
                    && gCurrent_race.opponent_list[j].car_spec->driver == eDriver_net_human) {
                if (pCar == gCurrent_race.opponent_list[j].car_spec) {
                    pCar->car_ID = (eVehicle_net_player << 8) + index;
                }
                index++;
            }
        }
        break;
    case eDriver_local_human:
        pCar->car_ID = 0;
        break;
#ifndef REC2_MATCHING
    default:
        break;
#endif
    }
    PossibleService();
    pCar->collision_info->box_face_ref = gFace_num__car - 2;
    pCar->collision_info->box_face_end = 0;
    pCar->collision_info->box_face_start = 0;
    pCar->collision_info->disable_move_rotate = 0;
    pCar->end_steering_damage_effect = 0;
    pCar->end_trans_damage_effect = 0;
    pCar->wheel_dam_offset[0] = 0.0f;
    pCar->wheel_dam_offset[1] = 0.0f;
    pCar->wheel_dam_offset[2] = 0.0f;
    pCar->wheel_dam_offset[3] = 0.0f;
    pCar->shadow_intersection_flags = 0;
    pCar->underwater_ability = 0;

    if (gNet_mode == eNet_mode_none) {
        net_player = NULL;
    } else {
        net_player = NetPlayerFromCar(pCar);
    }
    if (net_player != NULL && net_player->field_0x80) {
        pCar->invulnerable_no_crushage = 1;
        pCar->invulnerable_no_damage = 1;
        pCar->invulnerable_no_wastage = 1;
    } else {
        pCar->invulnerable_no_crushage = 0;
        pCar->invulnerable_no_damage = 0;
        pCar->invulnerable_no_wastage = 0;
    }
    pCar->wall_climber_mode = 0;
    pCar->grip_multiplier = 1.0f;
    pCar->damage_multiplier = 1.0f;
    pCar->field_0x4c8 = 1.0f;
    pCar->field_0x4d4 = 1.0f;
    pCar->bounce_rate = 0.0f;
    pCar->bounce_amount = 0.0f;
    pCar->knackered = 0;
    pCar->collision_info->last_special_volume = NULL;
    pCar->collision_info->auto_special_volume = NULL;
    RemoveFromCloakingList(pCar);
    TurnOffCloaking(NULL, pCar);
    if (pCar == NULL || pCar->driver != eDriver_local_human) {
        pCar->joystick.left = -1;
        pCar->joystick.right = -1;
    }
    TotallyRepairACar(pCar);
    SetCarSuspGiveAndHeight(pCar, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f);
    for (j = 0; j < REC2_ASIZE(pCar->powerups); j++) {
        pCar->powerups[j] = 0;
    }
    if (gNet_mode != eNet_mode_none && (net_player == NULL || !net_player->field_0x80)) {
        for (j = 0; j < (int)REC2_ASIZE(pCar->power_up_levels); j++) {
            pCar->power_up_levels[j] = gNet_mode != eNet_mode_none ? gInitial_APO[j].initial_network[gCurrent_net_game->type] : gInitial_APO[j].initial[gProgram_state.skill_level];
            pCar->power_up_slots[j] = gNet_mode != eNet_mode_none ? gInitial_APO_potential[j].initial_network[gCurrent_net_game->type] : gInitial_APO_potential[j].initial[gProgram_state.skill_level];
        }
    }
}

// FUNCTION: CARMA2_HW 0x00414400
// FUNCTION: CARMA2_SW 0x00414430
// FUNCTION: CARMA2_CHEAT 0x00414660
void C2_HOOK_FASTCALL InitialiseCar(tCar_spec* pCar) {
    InitialiseCar2(pCar, 1);
}

// FUNCTION: CARMA2_HW 0x00414410
// FUNCTION: CARMA2_SW 0x00414440
// FUNCTION: CARMA2_CHEAT 0x00414670
void C2_HOOK_FASTCALL InitialiseCarsEtc(tRace_info* pThe_race) {
    int i;
    int cat;
    int car_count;
    tCar_spec* car;
    br_bounds bnds;

    gProgram_state.initial_position = pThe_race->initial_position;
    gProgram_state.initial_yaw = pThe_race->initial_yaw;
    BrActorToBounds(&bnds, gProgram_state.track_spec.the_actor);
    gMin_world_y = bnds.min.v[1];
    gNum_active_non_cars = 0;
    for (cat = eVehicle_self; cat <= eVehicle_not_really; cat++) {
        if (cat == eVehicle_self) {
            car_count = 1;
        } else {
            car_count = GetCarCount(cat);
        }
        for (i = 0; i < car_count; i++) {
            PossibleService();
            if (cat == eVehicle_self) {
                car = &gProgram_state.current_car;
            } else {
                car = GetCarSpec(cat, i);
            }
            if (cat != eVehicle_not_really) {
                InitialiseCar2(car, 1);
            }
        }
    }
    gCamera_yaw = 0;
    if (gAction_replay_camera_mode == kActionReplayCameraMode_Manual) {
        gCamera_type = 0;
        gAction_replay_camera_mode = kActionReplayCameraMode_Standard;
    }
    InitialiseExternalCamera();
    if (gUnknown_car_collision_info != NULL && gProgram_state.current_car.collision_info != gUnknown_car_collision_info->parent) {
        PhysicsAddObjectList(gProgram_state.current_car.collision_info, gUnknown_car_collision_info);
    }
}

// FUNCTION: CARMA2_HW 0x00414510
// FUNCTION: CARMA2_SW 0x00414540
// FUNCTION: CARMA2_CHEAT 0x00414770
void C2_HOOK_FASTCALL SetInitialPosition(tRace_info* pThe_race, int pCar_index, tU32 pGrid_index) {
    int place_on_grid;
    int i;
    int start_i;
    int j;
    br_actor* car_actor;
    br_angle initial_yaw;
    br_scalar nearest_y_above;
    br_scalar nearest_y_below;
    int below_face_index;
    int above_face_index;
    br_model* below_model;
    br_model* above_model;
    tCar_spec* car;
    br_vector3 grid_offset;
    br_vector3 dist;
    br_vector3 real_pos;
    br_matrix34 initial_yaw_matrix;
    tCompressed_matrix3 compressed;
    int inactive;

    car = pThe_race->opponent_list[pCar_index].car_spec;
    car_actor = car->car_master_actor;
    BrMatrix34Identity(&car_actor->t.t.mat);
    place_on_grid = 1;
    if (gNet_mode != eNet_mode_none && !gCurrent_net_game->options.grid_start && pThe_race->count_network_start_points != 0) {
        start_i = i = IRandomBetween(0, pThe_race->count_network_start_points - 1);
        do {
            PossibleService();
            for (j = 0; j < gNumber_of_net_players; j++) {
                if (j != pCar_index) {
                    BrVector3Copy(&real_pos, &pThe_race->opponent_list[j].car_spec->car_master_actor->t.t.translate.t);
                    if (real_pos.v[0] > 500.0f) {
                        BrVector3Sub(&real_pos, &real_pos, &gInitial_position);
                    }
                    BrVector3Sub(&dist, &real_pos, &pThe_race->net_starts[i].pos);
                    if (BrVector3LengthSquared(&dist) < 16.0f) {
                        break;
                    }
                }
            }
            if (j == gNumber_of_net_players) {
                BrVector3Copy(&car_actor->t.t.translate.t, &pThe_race->net_starts[i].pos);
                initial_yaw = BrDegreeToAngle(pThe_race->net_starts[i].yaw);
                place_on_grid = 0;
                break;
            }
            i++;
            if (i == pThe_race->count_network_start_points) {
                i = 0;
            }
        } while (i != start_i);
    }
    if (gNet_mode == eNet_mode_none && (int)pGrid_index < 0) {
        BrVector3Copy(&car_actor->t.t.translate.t, &pThe_race->net_starts[-((int)pGrid_index + 1)].pos);
        initial_yaw = BrDegreeToAngle(pThe_race->net_starts[-((int)pGrid_index + 1)].yaw);
        place_on_grid = 0;
    }
    if (place_on_grid) {
        initial_yaw = BrDegreeToAngle(pThe_race->initial_yaw);
        BrMatrix34RotateY(&initial_yaw_matrix, initial_yaw);
        grid_offset.v[0] = -(br_scalar)((int)pGrid_index % 2);
        grid_offset.v[1] = 0.0f;
        grid_offset.v[2] = (br_scalar)((int)pGrid_index % 2) * 0.4f - (br_scalar)((int)pGrid_index / 2) * -2.0f;
        BrMatrix34ApplyV(&car_actor->t.t.translate.t, &grid_offset, &initial_yaw_matrix);
        BrVector3Accumulate(&car_actor->t.t.translate.t, &pThe_race->initial_position);
    }
    if (gTrack_actor != NULL) {
        FindBestY(&car_actor->t.t.translate.t, gTrack_actor, 10.0f, &nearest_y_above, &nearest_y_below, &above_model, &below_model, &above_face_index, &below_face_index);
        if (nearest_y_above != 30000.0f) {
            car_actor->t.t.translate.t.v[1] = nearest_y_above;
        } else if (nearest_y_below != -30000.0f) {
            car_actor->t.t.translate.t.v[1] = nearest_y_below;
        } else {
            car_actor->t.t.translate.t.v[1] = 0.0f;
        }
    }
    BrMatrix34PreRotateY(&car_actor->t.t.mat, initial_yaw);
    if (gNet_mode != eNet_mode_none) {
        CompressMatrix34(&compressed, &inactive, &car_actor->t.t.mat);
        ExpandMatrix34(&car_actor->t.t.mat, &compressed, inactive);
        BrMatrix34Copy(&gNet_players[pThe_race->opponent_list[pCar_index].net_player_index].initial_position, &car->car_master_actor->t.t.mat);
    }
    if (gNet_mode != eNet_mode_none && car->disabled && car_actor->t.t.translate.t.v[0] < 500.0f) {
        DisableCar(car);
    }
}

// FUNCTION: CARMA2_HW 0x004148d0
// FUNCTION: CARMA2_SW 0x00414900
// FUNCTION: CARMA2_CHEAT 0x00414b30
void C2_HOOK_FASTCALL SetInitialPositions(tRace_info* pThe_race) {
    int i;

    for (i = 0; i < pThe_race->number_of_racers; i++) {
        int grid_index = pThe_race->opponent_list[i].ranking;

        if (grid_index >= 0) {
            grid_index = i;
        }
        SetInitialPosition(pThe_race, i, grid_index);
    }
}

// InitialiseNonCar

// FUNCTION: CARMA2_HW 0x00414910
// FUNCTION: CARMA2_SW 0x00414940
void C2_HOOK_FASTCALL NewFaceListCallBack(tPhysics_object* pObject, tFace_ref* pFace) {
    br_bounds3 current_bounds;
    br_scalar old_d;
    float prop7;

    old_d = pObject->water_d;
    if (pObject->owner == NULL) {
        return;
    }
    prop7 = PHILGetObjectProperty(pObject, 7);
    if (pObject->flags_0x238 != 1 && prop7 == 0.0f) {
        return;
    }
    if (pObject != NULL
            && pObject->owner != NULL
            && pObject->flags_0x238 == 1
            && ((tCar_spec*)pObject->owner)->driver == eDriver_local_human
            && pObject->water_d != 10000.0f
            && gDouble_pling_water
            && BrVector3Dot(&pObject->water_normal, &pObject->field_0xf4.max) - pObject->water_d <= 0.0f) {
        gIn_the_sea = 1;
        FreezeCamera();
    }
    if (pFace != NULL && (float)fabs(pFace->normal.v[1]) > 0.9f) {
        BrVector3Copy(&pObject->water_normal, &pFace->normal);
        if (pObject->water_normal.v[1] < 0.0f) {
            BrVector3Negate(&pObject->water_normal, &pObject->water_normal);
        }
        pObject->water_d = BrVector3Dot(&pFace->v[0], &pObject->water_normal);
        if (pObject != NULL
            && pObject->owner != NULL
            && pObject->flags_0x238 == 1
            && ((tCar_spec*)pObject->owner)->driver == eDriver_local_human) {
            if (pFace->material->identifier[1] == '!') {
                if (BrVector3Dot(&pObject->field_0xf4.min, &pObject->water_normal) - pObject->water_d < 0.0f) {
                    GetNewBoundingBox(&current_bounds, &pObject->bb1, &pObject->actor->t.t.mat);
                    if (BrVector3Dot(&current_bounds.min, &pObject->water_normal) - pObject->water_d < 0.0f) {
                        gIn_the_sea = 1;
                        FreezeCamera();
                    }
                }
                gDouble_pling_water = 1;
            } else {
                gDouble_pling_water = 0;
            }
        }
    } else {
        pObject->water_d = 10000.f;
        if (pObject != NULL
                && pObject->owner != NULL
                && pObject->flags_0x238 == 1
                && ((tCar_spec*)pObject->owner)->driver == eDriver_local_human) {
            gIn_the_sea = gIn_the_sea == 1 ? 2 : 0;
        }
    }
    if (fabs(old_d - pObject->water_d) > 1e-05) {
        if (PHILGetObjectProperty(pObject, 6) != 0.f) {
            ARStartPipingSession(ePipe_chunk_extended_splash);
            AddExtendedSplashToPipingSession(pObject, pObject);
            AREndPipingSession();
        }
        if (pObject != NULL && pObject->owner != NULL && pObject->flags_0x238 == 1) {
            tCar_spec* owner = (tCar_spec*)pObject->owner;
            if (owner != NULL && owner->driver > 5) {
                ARStartPipingSession(ePipe_chunk_splash);
                AddSplashToPipingSession(pObject);
                AREndPipingSession();
                return;
            }
            ARStartPipingSession(ePipe_chunk_extended_splash);
            AddExtendedSplashToPipingSession(pObject, pObject->actor);
            AREndPipingSession();
            return;
        }
        if (pObject != NULL && pObject->owner != NULL && pObject->flags_0x238 >= 2 && pObject->flags_0x238 <= 4) {
            ARStartPipingSession(ePipe_chunk_extended_splash);
            AddExtendedSplashToPipingSession(pObject, pObject->owner);
            AREndPipingSession();
        }
    }
}

// FUNCTION: CARMA2_HW 0x00414ca0
// FUNCTION: CARMA2_SW 0x00414cd0
// FUNCTION: CARMA2_CHEAT 0x00414f00
int C2_HOOK_FASTCALL IsCarInTheSea(void) {

    return gIn_the_sea;
}

// RememberSafePosition

// ControlNetCars

// ControlOurCar

// CalcEngineForce

// PrepareCars

// FUNCTION: CARMA2_HW 0x004157e0
// FUNCTION: CARMA2_SW 0x00415810
// FUNCTION: CARMA2_CHEAT 0x00415a40
void C2_HOOK_FASTCALL CalcGraphicalWheelStuff(tCar_spec* pCar) {

    pCar->steering_angle = (br_scalar)BrRadianToDegree(atan((pCar->wpos[0].v[2] - pCar->wpos[2].v[2]) * (pCar->field_0x1260 + pCar->curvature)));
    pCar->lr_sus_position = (br_scalar)((pCar->wpos[0].v[1] - pCar->oldd[0]) / WORLD_SCALE_D);
    pCar->rr_sus_position = (br_scalar)((pCar->wpos[1].v[1] - pCar->oldd[1]) / WORLD_SCALE_D);
    pCar->lf_sus_position = (br_scalar)((pCar->wpos[2].v[1] - pCar->oldd[2]) / WORLD_SCALE_D);
    pCar->rf_sus_position = (br_scalar)((pCar->wpos[3].v[1] - pCar->oldd[3]) / WORLD_SCALE_D);
    PipeSingleGraphicalWheelStuff(pCar);
}

// FinishCars

// GetNonCars

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// STUB: CARMA2_HW 0x00415c40
// STUB: CARMA2_SW 0x00415c70
void C2_HOOK_FASTCALL GetNetPos(tCar_spec* pCar) {
    NOT_IMPLEMENTED();
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

void C2_HOOK_FASTCALL MungeCarsMass(tCar_spec* pCar, br_scalar pFactor) {

    pCar->collision_info->M *= pFactor;
    BrVector3Scale(&pCar->collision_info->I, &pCar->collision_info->I, pFactor);
}

// FUNCTION: CARMA2_HW 0x00415ef0
// FUNCTION: CARMA2_SW 0x00415f20
void C2_HOOK_FASTCALL AddDrag(const tCar_spec* pCar, tPhysics_object* pObject, br_scalar pDelta_time) {
    br_scalar drag;
    br_scalar k;
    br_vector3 v;

    drag = pDelta_time * 0.0005f;
    if (pObject->last_special_volume != NULL) {
        k = pObject->last_special_volume->viscosity_multiplier;
        if (pCar->underwater_ability) {
            k = (br_scalar)(k * 0.6);
        }
        drag *= k;
        drag *= pObject->water_depth_factor;
    }

    k = (br_scalar)(BrVector3Length(&pObject->v) * drag * WORLD_SCALE_D / pObject->M);
    BrVector3Scale(&v, &pObject->v, k);
    DRVector3Diminish(&pObject->v, &v);

    k = BrVector3Length(&pObject->omega) * drag;
    BrVector3Scale(&v, &pObject->omega, k);
    ApplyDiminishingTorque(pObject, &v);
}

// FUNCTION: CARMA2_HW 0x00416030
// FUNCTION: CARMA2_SW 0x00416060
void C2_HOOK_FASTCALL DragChildren(tCar_spec* pCar, tPhysics_object* pObject) {

    for (; pObject != NULL; pObject = pObject->next) {
        AddDrag(pCar, pObject, 0.04f);
        if (pObject->child != NULL) {
            DragChildren(pCar, pObject->child);
        }
    }
}

inline void C2_HOOK_FASTCALL DoCarStuff(tCar_spec* pCar) {

    BrMatrix34Copy(&pCar->car_master_actor->t.t.mat, &pCar->collision_info->transform_matrix);
    if (pCar->collision_info->field_0x261 == 16
            && pCar->collision_info->message_time == gPHIL_last_physics_tick) {
        if (pCar == NULL || pCar->driver != eDriver_local_human) {
            pCar->curvature = (int)pCar->collision_info->field_0x278 * pCar->maxcurve / 32767.0f;
        }
        if (gNet_mode == eNet_mode_host) {
            pCar->collision_info->field_0xf0 = 1;
            GetNetPos(pCar);
        } else {
            GetNetPos(pCar);
        }
    }
    if (!pCar->disabled) {
        if (!(pCar->collision_info->disable_move_rotate
                && gPalette_fade_time != 0
                && pCar != NULL
                && pCar->driver == eDriver_local_human)) {
            if (pCar->collision_info->box_face_ref != gFace_num__car
                    && (pCar->collision_info->box_face_ref != gFace_num__car - 1
                        || pCar->collision_info->box_face_start <= gFace_count)) {
                GetFacesNearObject(pCar->collision_info, &gWorld_callbacks);
            }
            if (pCar->dt != 0.0f) {
                MoveAndCollideCar(pCar, 0.04f);
            }
            if (pCar->collision_info->child != NULL) {
                ApplyGravity(pCar->collision_info->child);
                DragChildren(pCar, pCar->collision_info->child);
                PositionChildren(pCar->collision_info);
            }
        }
    }
}

inline void C2_HOOK_FASTCALL DoNonCarStuff(tNon_car_spec* pNon_car) {

    if (pNon_car->collision_info->field_0x261 != 0
            && pNon_car->collision_info->message_time == gPHIL_last_physics_tick) {
        GetNetPos((tCar_spec*)pNon_car);
    }
    if (pNon_car->flags & 0x10000) {
        if (pNon_car->field_0xf8 != 0 && pNon_car->field_0xf8 < GetRaceTime()) {
            pNon_car->field_0xf8 = 0;
            pNon_car->flags = (pNon_car->flags & 0xffff0100) | 0x100;
            pNon_car->collision_info->disable_move_rotate = 0;
        }
    }
    if (!pNon_car->collision_info->disable_move_rotate
            || (pNon_car->flags & 0xff) != 0
            || (pNon_car->flags & 0xff00) != 0) {
        pNon_car->collision_info->disable_move_rotate = 0;
        if (pNon_car->field_0xc4 != 0.0f) {
            MoveAndCollideNonCar(pNon_car, 0.04f);
        }
        if (pNon_car->collision_info->child != NULL) {
            ApplyGravity(pNon_car->collision_info->child);
            PositionChildren(pNon_car->collision_info);
        }
    }
}

void C2_HOOK_FASTCALL RemoveFlyingCar(tCar_spec* pCar) {

    pCar->collision_info->transform_matrix.m[3][1] += 1000.0f;
    BrMatrix34Copy(&pCar->car_master_actor->t.t.mat, &pCar->collision_info->transform_matrix);
    PositionChildren(pCar->collision_info);
    SetHierarchyDoingNothingFlag(pCar->collision_info, 0x1);
}

// RestoreFlyingCar

void C2_HOOK_FASTCALL GetDrivableOnList(tPhysics_object *pObjects) {
    tPhysics_object* object;

    gDrivable_on_count = 0;
    for (object = pObjects; object != NULL && gDrivable_on_count < REC2_ASIZE(gDrivable_on_list); object = object->next) {
        if (object->drivable_on) {
            gDrivable_on_list[gDrivable_on_count++] = object;
        }
    }
}

// FUNCTION: CARMA2_HW 0x00415890
// FUNCTION: CARMA2_SW 0x004158c0
void C2_HOOK_FASTCALL APTCPreCollision(void) {
    int i;

    GetDrivableOnList(gPHIL_list_collision_infos);

    BrVector3Copy(&gCar_to_view_original_v, &gCar_to_view->collision_info->v);

    for (i = 0; i < gNum_active_cars; i++) {
        if (gActive_car_list[i] != NULL && gActive_car_list[i]->driver > eDriver_5) {
            DoCarStuff(gActive_car_list[i]);
        }
    }
    for (i = 0; i < gNum_active_non_cars; i++) {
        DoNonCarStuff(gActive_non_car_list[i]);
    }
    for (i = 0; i < gNum_active_cars; i++) {
        if (gActive_car_list[i]->field_0x4c8 != 1.0f) {
            MungeCarsMass(gActive_car_list[i], gActive_car_list[i]->field_0x4c8);
        }
    }
    if (gCar_flying) {
        RemoveFlyingCar(gCar_to_view);
    }
    MinePreCollisionStuff();
    PedPreCollisionStuff();
    DronePreCollisionStuff();
}

// FUNCTION: CARMA2_HW 0x004161a0
// FUNCTION: CARMA2_SW 0x004161d0
void C2_HOOK_FASTCALL SetCollisionFlagsAndStuff(tPhysics_object* pObject) {
    tPhysics_object* child;
    tCar_spec* car;
    int collided;

    for (; pObject != NULL; pObject = pObject->next) {
        if (gNet_mode == eNet_mode_host) {
            collided = (pObject->collision_flag & 0x2) != 0 || (pObject->flags & 0x1000) != 0;
            for (child = pObject->child; child != NULL; child = child->next) {
                collided |= child->collision_flag & 0x2;
            }
            if (collided) {
                pObject->field_0x49c = gPHIL_last_physics_tick + 40;
                if (pObject != NULL && pObject->owner != NULL && pObject->flags_0x238 == 1) {
                    car = pObject->owner;
                    if (car->driver > 5 && car->car_crush_spec != NULL) {
                        SetAllShapeStatusFlags(car->car_crush_spec->network_stuff);
                    }
                }
            }
        }
        pObject->disable_move_rotate &= ~0x2;
        SetCollisionFlagsAndStuff(pObject->child);
    }
}

// APTCPostCollision

// APTCActiveHalted

// APTCPassiveActivated

// APTCChangedObjects

// ApplyPhysicsToCars

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// STUB: CARMA2_HW 0x004168c0
// STUB: CARMA2_SW 0x004168f0
void C2_HOOK_FASTCALL MoveAndCollideCar(tCar_spec* pCar, br_scalar pDt) {
    NOT_IMPLEMENTED();
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x00417030
// FUNCTION: CARMA2_SW 0x00417060
void C2_HOOK_FASTCALL MoveAndCollideNonCar(tNon_car_spec* pNon_car, br_scalar pDt) {

    if (pNon_car->collision_info->water_d != 10000.0f) {
        TestAutoSpecialVolume(pNon_car->collision_info);
    }
    MungeSpecialVolume(pNon_car->collision_info);
    if (pNon_car->field_0xc4 >= 0.0f) {
        pDt = pNon_car->field_0xc4;
    }
    NonCarCalcForce(pNon_car, pDt);
    BrMatrix34ApplyP(&pNon_car->pos, &pNon_car->centre_of_mass_world_scale, &pNon_car->car_master_actor->t.t.mat);
    BrVector3InvScale(&pNon_car->pos, &pNon_car->pos, WORLD_SCALE);
}

// FUNCTION: CARMA2_HW 0x00417180
// FUNCTION: CARMA2_SW 0x004171b0
// FUNCTION: CARMA2_CHEAT 0x004173e0
void C2_HOOK_FASTCALL ControlCar2(tCar_spec* pCar, br_scalar pDt) {
    br_scalar time_steps;

    pCar->acc_force = 0.0f;
    if (pCar->keys.acc) {
        pCar->acc_force = 7.0f * pCar->collision_info->M;
    }
    if (pCar->keys.dec) {
        pCar->acc_force = -(7.0f * pCar->collision_info->M);
    }
    if (pCar->keys.left) {
        if (pCar->turn_speed < 0.0f) {
            pCar->turn_speed = 0.0f;
        }
        if (pCar->curvature < 0.0f) {
            pCar->turn_speed = (float)(pCar->turn_speed + 0.01 * pDt / 0.04 / 2.0);
        } else {
            time_steps = pDt / 0.04f;
            pCar->turn_speed += time_steps * (0.05f / (5.0f + BrVector3Length(&pCar->collision_info->v))) / 2.0f;
        }
    }
    if (pCar->keys.right) {
        if (pCar->turn_speed > 0.0f) {
            pCar->turn_speed = 0.0f;
        }
        if (pCar->curvature > 0.0f) {
            pCar->turn_speed = (float)(pCar->turn_speed - 0.01 * pDt / 0.04 / 2.0);
        } else {
            time_steps = pDt / 0.04f;
            pCar->turn_speed -= time_steps * (0.05f / (5.0f + BrVector3Length(&pCar->collision_info->v))) / 2.0f;
        }
    }
    if (!pCar->keys.left && !pCar->keys.right) {
        pCar->turn_speed = 0.0f;
    }
    pCar->curvature += pCar->turn_speed;
    if (pCar->curvature > pCar->maxcurve) {
        pCar->curvature = pCar->maxcurve;
    }
    if (pCar->curvature < -pCar->maxcurve) {
        pCar->curvature = -pCar->maxcurve;
    }
}

// FUNCTION: CARMA2_HW 0x004173b0
// FUNCTION: CARMA2_SW 0x004173e0
// FUNCTION: CARMA2_CHEAT 0x00417610
void C2_HOOK_FASTCALL ControlCar3(tCar_spec* pCar, br_scalar pDt) {
    br_scalar time_steps;

    if (pCar->keys.left) {
        if (pCar->turn_speed < 0.0f) {
            pCar->turn_speed = 0.0f;
        }
        if (pCar->curvature < 0.0f || pCar->collision_info->omega.v[1] < 0.0f) {
            pCar->turn_speed = (float)(pCar->turn_speed + 0.01 * pDt / 0.04 / 2.0 * 3.0);
        } else {
            time_steps = pDt / 0.04f;
            pCar->turn_speed = (float)(pCar->turn_speed + time_steps * (0.05f / (5.0f + BrVector3Length(&pCar->collision_info->v))) / 2.0f * 0.75);
        }
    }
    if (pCar->keys.right) {
        if (pCar->turn_speed > 0.0f) {
            pCar->turn_speed = 0.0f;
        }
        if (pCar->curvature > 0.0f || pCar->collision_info->omega.v[1] > 0.0f) {
            pCar->turn_speed = (float)(pCar->turn_speed - 0.01 * pDt / 0.04 / 2.0 * 3.0);
        } else {
            time_steps = pDt / 0.04f;
            pCar->turn_speed = (float)(pCar->turn_speed - time_steps * (0.05f / (5.0f + BrVector3Length(&pCar->collision_info->v))) / 2.0f * 0.75);
        }
    }
    if (!pCar->keys.left && !pCar->keys.right) {
        pCar->turn_speed = 0.0f;
    }
    pCar->curvature += pCar->turn_speed;
    if (pCar->curvature > pCar->maxcurve) {
        pCar->curvature = pCar->maxcurve;
    }
    if (pCar->curvature < -pCar->maxcurve) {
        pCar->curvature = -pCar->maxcurve;
    }
}

// FUNCTION: CARMA2_HW 0x004175e0
// FUNCTION: CARMA2_SW 0x00417610
// FUNCTION: CARMA2_CHEAT 0x00417840
void C2_HOOK_FASTCALL ControlCar4(tCar_spec* pCar, br_scalar pDt) {

    if (pCar->keys.left) {
        if (pCar->turn_speed < 0.0f) {
            pCar->turn_speed = 0.0f;
        }
        if (pCar->collision_info->velocity_car_space.v[2] > 0.0f) {
            pCar->turn_speed = (float)(pCar->turn_speed + pDt / 4.0);
        } else if ((pCar->curvature < 0.0f || pCar->collision_info->omega.v[1] < -0.001) && pCar->turn_speed == 0.0f) {
            pCar->turn_speed = (float)(25.0f * pDt * (0.05 / (5.0 + WORLD_SCALE_D * BrVector3Length(&pCar->collision_info->v))));
            if (pCar->collision_info->omega.v[1] < -0.01) {
                pCar->turn_speed = (float)(pCar->turn_speed - pDt * pCar->collision_info->omega.v[1] / 4.0);
            }
        } else {
            pCar->turn_speed = (float)(pCar->turn_speed - 25.0f * pDt * (0.05 / (5.0 + WORLD_SCALE_D * BrVector3Length(&pCar->collision_info->v))) / -4.0);
        }
    }
    if (pCar->keys.right) {
        if (pCar->turn_speed > 0.0f) {
            pCar->turn_speed = 0.0f;
        }
        if (pCar->collision_info->velocity_car_space.v[2] > 0.0f) {
            pCar->turn_speed = (float)(pCar->turn_speed - pDt / 4.0);
        } else if ((pCar->curvature > 0.0f || pCar->collision_info->omega.v[1] > 0.001) && pCar->turn_speed == 0.0f) {
            pCar->turn_speed = (float)(25.0f * pDt * (0.05 / (5.0 + WORLD_SCALE_D * BrVector3Length(&pCar->collision_info->v))) * -1.0);
            if (pCar->collision_info->omega.v[1] < -0.01) {
                pCar->turn_speed = (float)(pCar->turn_speed - pDt * pCar->collision_info->omega.v[1] / 4.0);
            }
        } else {
            pCar->turn_speed = (float)(pCar->turn_speed - 25.0f * pDt * (0.05 / (5.00 + WORLD_SCALE_D * BrVector3Length(&pCar->collision_info->v))) / 4.0);
        }
    }
    if (!pCar->keys.left && !pCar->keys.right) {
        pCar->turn_speed = 0.0f;
    } else if (fabs(pCar->turn_speed) < fabs(2.0f * pDt * pCar->curvature) && pCar->curvature * pCar->turn_speed < 0.0f) {
        pCar->turn_speed = -(2.0f * pDt * pCar->curvature);
    }
    pCar->curvature += pCar->turn_speed;
    if (pCar->joystick.left > 0) {
        pCar->curvature = (float)pCar->joystick.left * (float)pCar->joystick.left / (float)UINT_MAX * pCar->maxcurve;
    } else if (pCar->joystick.right >= 0) {
        pCar->curvature = -((float)pCar->joystick.right * (float)pCar->joystick.right / (float)UINT_MAX) * pCar->maxcurve;
    }
    if (pCar->curvature > pCar->maxcurve) {
        pCar->curvature = pCar->maxcurve;
    }
    if (pCar->curvature < -pCar->maxcurve) {
        pCar->curvature = -pCar->maxcurve;
    }
}

// FUNCTION: CARMA2_HW 0x00417a20
// FUNCTION: CARMA2_SW 0x00417a50
// FUNCTION: CARMA2_CHEAT 0x00417c80
void C2_HOOK_FASTCALL ControlCar5(tCar_spec* pCar, br_scalar pDt) {
    br_scalar time_steps;

    pCar->acc_force = 0.0f;
    if (pCar->keys.acc) {
        pCar->acc_force = 7.0f * pCar->collision_info->M;
    }
    if (pCar->keys.dec) {
        pCar->acc_force = -(7.0f * pCar->collision_info->M);
    }
    if (pCar->keys.left) {
        if (pCar->turn_speed < 0.0f) {
            pCar->turn_speed = 0.0f;
        }
        if (pCar->curvature < 0.0f) {
            pCar->turn_speed = (float)(pCar->turn_speed + 0.01 * pDt / 0.04 / 2.0 * 0.5);
        } else {
            time_steps = pDt / 0.04f;
            pCar->turn_speed = (float)(pCar->turn_speed + time_steps * (0.05f / (5.0f + BrVector3Length(&pCar->collision_info->v))) / 2.0f * 0.5);
        }
    }
    if (pCar->keys.right) {
        if (pCar->turn_speed > 0.0f) {
            pCar->turn_speed = 0.0f;
        }
        if (pCar->curvature > 0.0f) {
            pCar->turn_speed = (float)(pCar->turn_speed - 0.01 * pDt / 0.04 / 2.0 * 0.5);
        } else {
            time_steps = pDt / 0.04f;
            pCar->turn_speed = (float)(pCar->turn_speed - time_steps * (0.05f / (5.0f + BrVector3Length(&pCar->collision_info->v))) / 2.0f * 0.5);
        }
    }
    if (!pCar->keys.left && !pCar->keys.right) {
        pCar->turn_speed = 0.0f;
        if (pCar->curvature < 0.0f && !pCar->keys.holdw) {
            time_steps = pDt / 0.04f;
            pCar->curvature = (float)(pCar->curvature + (0.05f / (5.0f + BrVector3Length(&pCar->collision_info->v))) * time_steps / 2.0f * 4.0);
            if (pCar->curvature > 0.0f) {
                pCar->curvature = 0.0f;
            }
        } else if (pCar->curvature > 0.0f && !pCar->keys.holdw) {
            time_steps = pDt / 0.04f;
            pCar->curvature = (float)(pCar->curvature - (0.05f / (5.0f + BrVector3Length(&pCar->collision_info->v))) * time_steps / 2.0f * 4.0);
            if (pCar->curvature < 0.0f) {
                pCar->curvature = 0.0f;
            }
        }
    }
    pCar->curvature += pCar->turn_speed;
    if (pCar->curvature > pCar->maxcurve) {
        pCar->curvature = pCar->maxcurve;
    }
    if (pCar->curvature < -pCar->maxcurve) {
        pCar->curvature = -pCar->maxcurve;
    }
    pCar->keys.left = 1;
}

// FUNCTION: CARMA2_HW 0x00417de0
// FUNCTION: CARMA2_SW 0x00417e10
// FUNCTION: CARMA2_CHEAT 0x00418040
void C2_HOOK_FASTCALL ControlCar1(tCar_spec* pCar, br_scalar pDt) {
    br_scalar time_steps;

    pCar->acc_force = 0.0f;
    if (pCar->keys.acc) {
        pCar->acc_force = 7.0f * pCar->collision_info->M;
    }
    if (pCar->keys.dec) {
        pCar->acc_force = -(7.0f * pCar->collision_info->M);
    }
    if (pCar->keys.left) {
        if (pCar->curvature < 0.0f) {
            pCar->curvature = (float)(pCar->curvature + pDt * 0.25);
        } else {
            time_steps = pDt / 0.04f;
            pCar->curvature = (float)(pCar->curvature + time_steps * (0.05f / (5.0f + BrVector3Length(&pCar->collision_info->v))));
        }
    }
    if (pCar->keys.right) {
        if (pCar->curvature > 0.0f) {
            pCar->curvature = (float)(pCar->curvature - pDt * 0.25);
        } else {
            time_steps = pDt / 0.04f;
            pCar->curvature = (float)(pCar->curvature - time_steps * (0.05f / (5.0f + BrVector3Length(&pCar->collision_info->v))));
        }
    }
    if (pCar->curvature > pCar->maxcurve) {
        pCar->curvature = pCar->maxcurve;
    }
    if (pCar->curvature < -pCar->maxcurve) {
        pCar->curvature = -pCar->maxcurve;
    }
}

// SteeringSelfCentre

// NonCarSnapOff

// TestNonCarSnapOff

// TumbleObjectWithV

// TumbleObject

// FUNCTION: CARMA2_HW 0x00418230
// FUNCTION: CARMA2_SW 0x00418260
// FUNCTION: CARMA2_CHEAT 0x00418490
void C2_HOOK_FASTCALL MakeLiftGoUp(tNon_car_spec* pNon_car) {

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tNon_car_spec, flags, 0x100);

    if (gNet_mode != eNet_mode_client) {
        pNon_car->flags &= ~0xff;
        pNon_car->flags |= 0x1;
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// STUB: CARMA2_HW 0x00418250
// STUB: CARMA2_SW 0x00418280
void C2_HOOK_FASTCALL NonCarCalcForce(tNon_car_spec* pNon_car, br_scalar pDt) {
    NOT_IMPLEMENTED();
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// DoBumpiness

// SmashFacesWithWheels

// ConditionallyNoteSkid

// NudgeObject

// CalcForce

// DoRevs

inline void C2_HOOK_FASTCALL ScrapeNoise(br_scalar pVelocity, br_vector3* pPosition, int pMaterial) {
    // GLOBAL: CARMA2_HW 0x00679400
    // GLOBAL: CARMA2_SW 0x00673b70
    // GLOBAL: CARMA2_CHEAT 0x00680cb0
    static tS3_sound_tag scrape_tag;
    // GLOBAL: CARMA2_HW 0x00679404
    // GLOBAL: CARMA2_SW 0x00673b74
    // GLOBAL: CARMA2_CHEAT 0x00680cb4
    static tS3_volume last_scrape_vol;
    tS3_volume vol;
    br_vector3 velocity;

    vol = (tS3_volume)((int)(pVelocity * 7.0f) * WORLD_SCALE_D);
    if (gCurrent_race.material_modifiers[pMaterial].scrape_noise_index == -1) {
        return;
    }
    if ((scrape_tag == 0 || !DRS3SoundStillPlaying(scrape_tag)) && vol > 30) {
        BrVector3SetFloat(&velocity, 0.0f, 0.0f, 0.0f);
        scrape_tag = DRS3StartSound3D(gCar_outlet,
            gMetal_scrape_sound_id[IRandomBetween(0, REC2_ASIZE(gMetal_scrape_sound_id) - 1)],
            pPosition, &velocity, 1, vol, IRandomBetween(0xc000, 0x14000), 0x10000);
        last_scrape_vol = vol;
    } else if (vol > last_scrape_vol) {
        DRS3ChangeVolume(scrape_tag, vol);
        last_scrape_vol = vol;
    }
}

// SkidNoise

// StopSkid

// FUNCTION: CARMA2_HW 0x0041ddc0
// FUNCTION: CARMA2_SW 0x0041ddf0
// FUNCTION: CARMA2_CHEAT 0x0041e020
void C2_HOOK_FASTCALL CrashNoise(br_vector3* pForce, br_vector3* pPosition, int pMaterial) {
    // GLOBAL: CARMA2_HW 0x00679410
    // GLOBAL: CARMA2_SW 0x00673b80
    // GLOBAL: CARMA2_CHEAT 0x00680cc0
    static int crunch_tag;
    int vol;
    br_vector3 velocity;

    vol = (int)(60.0 * BrVector3Length(pForce));
    if (gCurrent_race.material_modifiers[pMaterial].crash_noise_index != -1) {
        if (vol > 255) {
            vol = 255;
        }
        if ((crunch_tag == 0 || !DRS3SoundStillPlaying(crunch_tag)) && vol > 30) {
            gLast_crunch_vol = vol;
            BrVector3Set(&velocity, 0.0f, 0.0f, 0.0f);
            crunch_tag = DRS3StartSound3D(gCar_outlet,
                gMetal_crunch_sound_id[IRandomBetween(0, REC2_ASIZE(gMetal_crunch_sound_id) - 1)],
                pPosition, &velocity, 1, vol, IRandomBetween(0xc000, 0x14000), 0x10000);
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// FUNCTION: CARMA2_HW 0x0041deb0
// FUNCTION: CARMA2_SW 0x0041dee0
// FUNCTION: CARMA2_CHEAT 0x0041e110
void C2_HOOK_FASTCALL CrushAndDamageCar(tCar_spec* pCar, br_vector3* pPosition, br_vector3* pForce_car_space, tCar_spec* pCar2, int pCount_points, br_vector3* pPoints, br_actor* pActor) {
    br_vector3 force;
    br_vector3 force_for_bodywork;
    br_vector3 car_to_cam;
    br_vector3 pos_w;
    br_matrix34 m;
    br_scalar ts;
    br_scalar fudge_multiplier;

    if (pCar2 != NULL) {
        if (pCar2->field_0xc8 == NULL || (pCar2 != NULL && pCar2->driver > eDriver_5)) {
            pCar2->field_0xc8 = pCar;
        }
        if (pCar->field_0xc8 == NULL || (pCar != NULL && pCar->driver > eDriver_5)) {
            pCar->field_0xc8 = pCar2;
        }
    }
    if (pCar == NULL || pCar->driver <= eDriver_5) {
        return;
    }
    if (gNet_mode != eNet_mode_none) {
        fudge_multiplier = gCar_softness.initial_network[gCurrent_net_game->type];
    } else {
        fudge_multiplier = gCar_softness.initial[gProgram_state.skill_level];
    }
    if (pCar->driver == eDriver_oppo) {
        BrVector3Sub(&car_to_cam, &pCar->pos, (br_vector3*)gCamera_to_world.m[3]);
        if (BrVector3LengthSquared(&car_to_cam) > 200.0f) {
            return;
        }
    }
    if (pCar2 != NULL) {
        if (pCar2->driver > eDriver_5) {
            TwoCarsHitEachOther(pCar, pCar2);
        }
        if (pCar->driver >= eDriver_net_human) {
            fudge_multiplier = (br_scalar)(gArmour_starting_value[pCar->power_up_levels[0]] * 1.2) * fudge_multiplier;
        }
        if (pCar2->driver >= eDriver_net_human) {
            fudge_multiplier = (br_scalar)(fudge_multiplier * (gOffensive_starting_value[pCar2->power_up_levels[2]] * 0.9 * pCar2->damage_multiplier * (gNet_mode != eNet_mode_none ? gCar_car_damage_multiplier.initial_network[gCurrent_net_game->type] : gCar_car_damage_multiplier.initial[gProgram_state.skill_level])));
        }
        if (pCar->driver == eDriver_oppo && pCar2->driver == eDriver_oppo) {
            fudge_multiplier *= 0.2f;
        }
        if (pCar2->driver > eDriver_5) {
            fudge_multiplier = (br_scalar)(fudge_multiplier / ((pCar2->softness_factor + 0.7) / 0.7));
        } else {
            pCar2 = NULL;
        }
    } else if (pCar->driver == eDriver_oppo) {
        fudge_multiplier = pCar->softness_factor * fudge_multiplier;
        if ((int)(PDGetTotalTime() - pCar->time_last_hit) > 5000) {
            fudge_multiplier *= 0.2f;
        }
    }
    // FIXME: BrVector3Scale(&force, pForce_car_space, fudge_multiplier * 0.2f);
    force.v[0] = (pForce_car_space->v[0]) * (fudge_multiplier * 0.2f);
    force.v[1] = (pForce_car_space->v[1]) * (fudge_multiplier * 0.2f);
    force.v[2] = (pForce_car_space->v[2]) * (fudge_multiplier * 0.2f);
    ts = BrVector3LengthSquared(&force);
    if (pCar->driver <= eDriver_5 || !pCar->invulnerable_no_damage) {
        pCar->damage_magnitude_accumulator += ts;
    }
    if (pCar->driver >= eDriver_net_human) {
        if (pCar->field_0x4c8 != 1.0) {
            // FIXME: BrVector3InvScale(&force, &force, pCar->field_0x4c8);
            force.v[0] = force.v[0] / (pCar->field_0x4c8);
            force.v[1] = force.v[1] / (pCar->field_0x4c8);
            force.v[2] = force.v[2] / (pCar->field_0x4c8);
        }
        BrVector3Scale(&force_for_bodywork, &force, 0.5f);
        if (pCar->driver == eDriver_local_human) {
            DoPratcamHit(&force);
        }
    } else {
        BrVector3Scale(&force_for_bodywork, &force, 1.5f);
    }
    if (gNet_mode == eNet_mode_host && gCurrent_net_game->type == eNet_game_type_foxy && pCar2 != NULL
        && pCar->driver >= eDriver_net_human && pCar2->driver >= eDriver_net_human) {
        if (pCar == gNet_players[gIt_or_fox].car && !pCar2->knackered) {
            CarInContactWithFox(NetPlayerFromCar(pCar2));
        } else if (pCar2 == gNet_players[gIt_or_fox].car && !pCar->knackered) {
            CarInContactWithFox(NetPlayerFromCar(pCar));
        }
    }
    if (gNet_mode != eNet_mode_client || pCar2 == NULL) {
        DamageSystems(pCar, pPosition, &force, pCar2 != NULL);
    }
    QueueCarCrush(pCar, pCount_points, pPoints, &force_for_bodywork, gPHIL_last_physics_tick);
    if (pCar2 != NULL && pCar2->driver == eDriver_local_human && ts > 0.003) {
        PipeSingleCarIncident(pCar, pPosition, ts);
    }
    if (pCar2 == NULL && pCar->driver == eDriver_local_human && ts > 0.003) {
        BrMatrix34Copy(&m, &pCar->car_master_actor->t.t.mat);
        m.m[3][0] /= WORLD_SCALE;
        m.m[3][1] /= WORLD_SCALE;
        m.m[3][2] /= WORLD_SCALE;
        BrMatrix34ApplyP(&pos_w, pPosition, &m);
        PipeSingleWallIncident(ts, &pos_w);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

/* FIXME: pFace is not used (the Mac build passes it) */
inline int C2_HOOK_FASTCALL PointInFaceByQuiteABitActually(br_scalar pD, br_vector3* pPoint, br_vector3* pNormal, tFace_ref* pFace, br_vector3* pV0, br_vector3* pV1, br_vector3* pV2) {
    br_scalar dist;
    br_vector3 p;
    int axis;
    int a;
    int b;
    br_scalar e1_a;
    br_scalar e1_b;
    br_scalar e2_a;
    br_scalar p_a;
    br_scalar p_b;
    br_scalar det;
    br_scalar u;
    br_scalar v;

    dist = DistanceFromFaceND(pPoint, pNormal, pD);
    if (fabs(dist) > 0.5) {
        return 0;
    }
    dist = -dist;
    p.v[0] = pNormal->v[0] * dist + pPoint->v[0];
    p.v[1] = pNormal->v[1] * dist + pPoint->v[1];
    p.v[2] = pNormal->v[2] * dist + pPoint->v[2];
    if (fabs(pNormal->v[0]) < fabs(pNormal->v[1])) {
        axis = 1;
    } else {
        axis = 0;
    }
    if (fabs(pNormal->v[axis]) < fabs(pNormal->v[2])) {
        axis = 2;
    }
    if (axis == 0) {
        a = 1;
        b = 2;
    } else if (axis == 1) {
        a = 0;
        b = 2;
    } else {
        a = 0;
        b = 1;
    }
    e1_a = pV1->v[a] - pV0->v[a];
    e1_b = pV1->v[b] - pV0->v[b];
    e2_a = pV2->v[a] - pV0->v[a];
    p_a = p.v[a] - pV0->v[a];
    p_b = p.v[b] - pV0->v[b];
    if (fabs(e1_a) > 2.384185791015625e-7) {
        det = (pV2->v[b] - pV0->v[b]) * e1_a - e1_b * e2_a;
        if (det == 0.0f) {
            return 0;
        }
        v = (p_b * e1_a - p_a * e1_b) / det;
        u = (p_a - v * e2_a) / e1_a;
    } else {
        v = p_a / e2_a;
        u = (p_b - v * (pV2->v[b] - pV0->v[b])) / e1_b;
    }
    if (u >= 0.0001 && v >= 0.0001 && u + v <= 0.999) {
        return 1;
    } else {
        return 0;
    }
}

inline int C2_HOOK_FASTCALL DoEnvironmentSmashes(tPhysics_joint_force* pForces, br_scalar* pImpulses, int pCount) {
    int i;
    int j;
    int k;
    int l;
    int count_smashed;
    int smashed[20];
    tPhysics_joint_force* force;
    tPhysics_object* object;
    tFace_ref* face;
    br_scalar threshold;
    br_scalar result;
    br_scalar d0;
    br_scalar d1;
    br_scalar d2;
    br_vector3 force_v;
    br_vector3 pos;
    br_vector3 world_pos;
    br_vector3 vel;
    br_vector3 world_vel;
    br_vector3 world_force;

    threshold = -1.0f;
    count_smashed = 0;
    for (i = 0; i < pCount; i++) {
        force = &pForces[i];
        if (pImpulses[i] <= 0.02f) {
            continue;
        }
        face = force->field_0xc;
        if (force->object_b == NULL && face != NULL
                && ((face->material != NULL && face->material->identifier != NULL
                        && strlen(face->material->identifier) == 11 && face->material->identifier[5] == '|')
                    || (face->a != NULL && face->a->identifier != NULL
                        && ((strlen(face->a->identifier) == 11 && face->a->identifier[5] == '|')
                            || face->a->identifier[1] == (char)0xa3)))) {
            BrVector3Scale(&force_v, &force->direction_a, pImpulses[i]);
            BrVector3Add(&pos, &force->object_a->cmpos, &force->point_a);
            if (force->type == 0) {
                BrVector3Copy(&world_pos, &force->point_b);
                if (!PointInFaceByQuiteABitActually(face->d, &world_pos, &face->normal, face, &face->v[0], &face->v[1], &face->v[2])) {
                    d0 = Vector3DistanceSquared(&world_pos, &face->v[0]);
                    d1 = Vector3DistanceSquared(&world_pos, &face->v[1]);
                    d2 = Vector3DistanceSquared(&world_pos, &face->v[2]);
                    if (d0 < d1 && d0 < d2) {
                        j = 0;
                        k = 1;
                        l = 2;
                    } else if (d1 < d0 && d1 < d2) {
                        j = 1;
                        k = 0;
                        l = 2;
                    } else {
                        j = 2;
                        k = 1;
                        l = 0;
                    }
                    world_pos.v[0] = (br_scalar)(face->v[j].v[0] * 0.98 + (face->v[k].v[0] + face->v[l].v[0]) * 0.01);
                    world_pos.v[1] = (br_scalar)(face->v[j].v[1] * 0.98 + (face->v[k].v[1] + face->v[l].v[1]) * 0.01);
                    world_pos.v[2] = (br_scalar)(face->v[j].v[2] * 0.98 + (face->v[k].v[2] + face->v[l].v[2]) * 0.01);
                }
            } else {
                BrMatrix34ApplyP(&world_pos, &pos, &force->object_a->transform_matrix);
            }
            BrVector3Cross(&vel, &force->object_a->omega, &pos);
            BrVector3Accumulate(&vel, &force->object_a->velocity_car_space);
            BrMatrix34ApplyV(&world_vel, &vel, &force->object_a->transform_matrix);
            BrMatrix34ApplyV(&world_force, &force_v, &force->object_a->transform_matrix);
            result = SmashEnvironment(force->object_a, face, pImpulses[i], &world_pos, &world_vel, &world_force, 1, 0);
            if (result != -1.0f && threshold == -1.0f) {
                threshold = result;
            }
            if (threshold != -1.0f && count_smashed < REC2_ASIZE(smashed)) {
                smashed[count_smashed] = i;
                count_smashed++;
            }
        } else if (force->object_b != NULL) {
            object = NULL;
            if (force->object_a->actor != NULL && force->object_a->actor->identifier != NULL
                    && force->object_a->actor->identifier[0] == '&'
                    && gSmashable_track_indexable_triggers[(force->object_a->actor->identifier[1] - '0') * 10 + (force->object_a->actor->identifier[2] - '0')] != NULL) {
                BrVector3Scale(&force_v, &force->direction_a, pImpulses[i]);
                BrVector3Add(&pos, &force->point_a, &force->object_a->cmpos);
                object = force->object_a;
            } else if (force->object_b->actor != NULL && force->object_b->actor->identifier != NULL
                    && force->object_b->actor->identifier[0] == '&'
                    && gSmashable_track_indexable_triggers[(force->object_b->actor->identifier[1] - '0') * 10 + (force->object_b->actor->identifier[2] - '0')] != NULL) {
                BrVector3Scale(&force_v, &force->direction_b, pImpulses[i]);
                BrVector3Add(&pos, &force->point_b, &force->object_b->cmpos);
                object = force->object_b;
            }
            if (object != NULL) {
                BrVector3Cross(&vel, &object->omega, &pos);
                BrVector3Accumulate(&vel, &object->velocity_car_space);
                BrMatrix34ApplyV(&world_vel, &vel, &object->transform_matrix);
                BrMatrix34ApplyV(&world_force, &force_v, &object->transform_matrix);
                BrMatrix34ApplyP(&world_pos, &pos, &object->transform_matrix);
#if defined(_MSC_VER) && _MSC_VER >= 1400
#pragma warning(push)
#pragma warning(disable : 4244) // '=' : conversion from 'double ' to 'br_scalar ', possible loss of data
#endif
                BrVector3Scale(&world_force, &world_force, WORLD_SCALE_D);
#if defined(_MSC_VER) && _MSC_VER >= 1400
#pragma warning(pop)
#endif
                result = BashObject(object, object->actor, pImpulses[i], &world_pos, &world_vel, &world_force, 0, 0);
                if (result != -1.0f && threshold == -1.0f) {
                    threshold = result;
                }
                if (threshold != -1.0f && count_smashed < REC2_ASIZE(smashed)) {
                    smashed[count_smashed] = i;
                    count_smashed++;
                }
            }
        }
    }
    FlushSmashQueue(1);
    if (count_smashed != 0) {
        ReduceEffectOfForces(pForces, pImpulses, pCount, smashed, count_smashed, threshold);
        return 1;
    } else {
        return 0;
    }
}

// FUNCTION: CARMA2_HW 0x0041c1b0
// FUNCTION: CARMA2_SW 0x0041c1e0
// FUNCTION: CARMA2_CHEAT 0x0041c410
int C2_HOOK_FASTCALL ProcessForcesCallback(tPhysics_joint_force* pForces, br_scalar* pImpulses, int pCount) {
    int i;
    int j;
    int count;
    int material;
    int force_in_world;
    tU8 done[40]; /* FIXME: size unknown */
    tPhysics_joint_force* force;
    tPhysics_joint_force* other;
    tPhysics_object* object_a;
    tPhysics_object* object_b;
    tCar_spec* car_a;
    tCar_spec* car_b;
    tNon_car_spec* non_car;
    br_scalar total;
    br_scalar impulse;
    br_scalar ts;
    br_vector3 pos_a;
    br_vector3 pos_b;
    br_vector3 force_a;
    br_vector3 force_b;
    br_vector3 points_a[4];
    br_vector3 points_b[4];
    br_vector3 tv;
    br_vector3 vel;
    br_vector3 world_vel;
    br_vector3 world_pos;
    br_vector3 world_force;
    br_vector3 pinball_v;

    if (DoEnvironmentSmashes(pForces, pImpulses, pCount)) {
        return 0;
    }
    if (DoSplitting(pForces, pImpulses, pCount)) {
        return 0;
    }
    if (DoJointSnapping(pForces, pImpulses, pCount)) {
        return 0;
    }
    for (i = 0; i < pCount; i++) {
        done[i] = 0;
    }
    for (i = 0; i < pCount; i++) {
        if (done[i]) {
            continue;
        }
        force = &pForces[i];
        force_in_world = 0;
        BrVector3Scale(&pos_a, &force->point_a, pImpulses[i]);
        BrVector3Scale(&force_a, &force->direction_a, pImpulses[i]);
        BrVector3Add(&points_a[0], &force->point_a, &force->object_a->cmpos);
        if (force->object_b != NULL) {
            BrVector3Scale(&pos_b, &force->point_b, pImpulses[i]);
            BrVector3Scale(&force_b, &force->direction_b, -pImpulses[i]);
            BrVector3Add(&points_b[0], &force->object_b->cmpos, &force->point_b);
        }
        total = pImpulses[i];
        done[i] = 1;
        count = 1;
        for (j = i + 1; j < pCount; j++) {
            if (count == 4) {
                break;
            }
            if (done[j]) {
                continue;
            }
            other = &pForces[j];
            impulse = pImpulses[j];
            if (other->object_a == force->object_a && other->object_b == force->object_b
                    && BrVector3Dot(&other->direction_a, &force->direction_a) > 0.707107f) {
                if (impulse != 0.0f) {
                    BrVector3Scale(&tv, &other->point_a, impulse);
                    BrVector3Accumulate(&pos_a, &tv);
                    BrVector3Scale(&tv, &other->direction_a, impulse);
                    BrVector3Accumulate(&force_a, &tv);
                    total += impulse;
                }
                BrVector3Add(&points_a[count], &other->object_a->cmpos, &other->point_a);
                if (other->object_b != NULL) {
                    if (impulse != 0.0f) {
                        BrVector3Scale(&tv, &other->point_b, impulse);
                        BrVector3Accumulate(&pos_b, &tv);
                        BrVector3Scale(&tv, &other->direction_b, -impulse);
                        BrVector3Accumulate(&force_b, &tv);
                    }
                    BrVector3Add(&points_b[count], &other->object_b->cmpos, &other->point_b);
                }
                count++;
                done[j] = 1;
            } else if (other->object_b == force->object_a && other->object_a == force->object_b
                    && BrVector3Dot(&other->direction_b, &force->direction_a) < -0.707107f) {
                if (impulse != 0.0f) {
                    BrVector3Scale(&tv, &other->point_b, impulse);
                    BrVector3Accumulate(&pos_a, &tv);
                    BrVector3Scale(&tv, &other->direction_b, -impulse);
                    BrVector3Accumulate(&force_a, &tv);
                    BrVector3Scale(&tv, &other->point_a, impulse);
                    BrVector3Accumulate(&pos_b, &tv);
                    BrVector3Scale(&tv, &other->direction_a, impulse);
                    BrVector3Accumulate(&force_b, &tv);
                    total += impulse;
                }
                BrVector3Add(&points_a[count], &other->object_b->cmpos, &other->point_b);
                BrVector3Add(&points_b[count], &other->object_a->cmpos, &other->point_a);
                count++;
                done[j] = 1;
            }
        }
        object_a = force->object_a;
        object_b = force->object_b;
        pos_a.v[0] = pos_a.v[0] / total + object_a->cmpos.v[0];
        pos_a.v[1] = pos_a.v[1] / total + object_a->cmpos.v[1];
        pos_a.v[2] = pos_a.v[2] / total + object_a->cmpos.v[2];
        if (object_b != NULL) {
            pos_b.v[0] = object_b->cmpos.v[0] + pos_b.v[0] / total;
            pos_b.v[1] = object_b->cmpos.v[1] + pos_b.v[1] / total;
            pos_b.v[2] = object_b->cmpos.v[2] + pos_b.v[2] / total;
        }
        car_a = NULL;
        car_b = NULL;
        if (object_a != NULL) {
            car_a = object_a->owner;
        }
        if (object_b != NULL) {
            car_b = object_b->owner;
        }
        if (object_a != NULL && car_a != NULL && object_a->flags_0x238 == 1 && car_a->driver == eDriver_local_human) {
            if (total > 0.02f) {
                FUN_0045c910(car_a, &pos_a, &force_a, total);
            }
        } else if (object_b != NULL && car_b != NULL && object_b->flags_0x238 == 1 && car_b->driver == eDriver_local_human && total > 0.02f) {
            FUN_0045c910(car_b, &pos_b, &force_b, total);
        }
        if (object_a != NULL && car_a != NULL && object_a->flags_0x238 == 1 && total > 0.02f) {
            if (object_b != NULL && car_b != NULL && object_b->flags_0x238 == 1) {
                CrushAndDamageCar(car_a, &pos_a, &force_a, car_b, count, points_a, object_a->actor);
                CrushAndDamageCar(car_b, &pos_b, &force_b, car_a, count, points_b, object_b->actor);
                CrashEarnings(car_a, car_b);
                if (BrVector3LengthSquared(&object_a->v) > 0.0009 || BrVector3LengthSquared(&object_b->v) > 0.0009) {
                    BrVector3Add(&world_vel, &object_b->v, &object_b->v);
                    BrVector3Scale(&world_vel, &world_vel, 0.5f);
                    BrMatrix34ApplyV(&world_force, &force_a, &object_a->transform_matrix);
                    BrMatrix34ApplyP(&world_pos, &pos_a, &object_a->transform_matrix);
#if defined(_MSC_VER) && _MSC_VER >= 1400
#pragma warning(push)
#pragma warning(disable : 4244) // '=' : conversion from 'double ' to 'br_scalar ', possible loss of data
#endif
                    BrVector3Scale(&world_force, &world_force, WORLD_SCALE_D);
                    force_in_world = 1;
                    CreateSparkShower(&world_pos, &world_vel, &world_force, car_a, car_b);
                    CrashNoise(&world_force, &world_pos, 0);
                }
            } else {
                CrushAndDamageCar(car_a, &pos_a, &force_a, NULL, count, points_a, object_a->actor);
                if (object_b == NULL && force->field_0xc != NULL) {
                    if (object_a->v.v[1] < -20.0f / WORLD_SCALE) {
                        BrVector3Scale(&force_a, &force_a, 2.0f);
                    }
                    CrashEarnings(car_a, NULL);
                    if (BrVector3LengthSquared(&object_a->v) > 0.0009) {
                        BrVector3Cross(&vel, &object_a->omega, &pos_a);
                        BrVector3Accumulate(&vel, &object_a->velocity_car_space);
                        BrMatrix34ApplyV(&world_vel, &vel, &object_a->transform_matrix);
                        BrMatrix34ApplyV(&world_force, &force_a, &object_a->transform_matrix);
                        BrMatrix34ApplyP(&world_pos, &pos_a, &object_a->transform_matrix);
                        BrVector3Scale(&world_force, &world_force, WORLD_SCALE_D);
                        material = ((tFace_ref*)force->field_0xc)->material->identifier[0] - '/';
                        if (material < 0 || material > 9) {
                            material = 0;
                        }
                        force_in_world = 1;
                        non_car = object_a->owner;
                        if ((car_a != NULL && car_a->driver > eDriver_5) || (non_car->flags & 0x200000)) {
                            CreateSparks(&world_pos, &world_vel, &world_force, gCurrent_race.material_modifiers[material].sparkiness, car_a);
                        }
                        CrashNoise(&world_force, &world_pos, material);
                        ScrapeNoise(BrVector3Length(&world_vel), &world_pos, material);
                    }
                }
            }
        }
        if (total > 0.0005f) {
            if (object_a != NULL && object_a->owner != NULL && object_a->flags_0x238 >= 2 && object_a->flags_0x238 <= 4
                    && !(object_b != NULL && object_b->owner != NULL && object_b->flags_0x238 >= 2 && object_b->flags_0x238 <= 4)) {
                BrMatrix34ApplyP(&world_pos, &pos_a, &object_a->transform_matrix);
                PedProcessForces(object_a, object_b, force->field_0xc, pImpulses[i], &world_pos);
            } else if (object_b != NULL && object_b->owner != NULL && object_b->flags_0x238 >= 2 && object_b->flags_0x238 <= 4
                    && !(object_a != NULL && object_a->owner != NULL && object_a->flags_0x238 >= 2 && object_a->flags_0x238 <= 4)) {
                BrMatrix34ApplyP(&world_pos, &pos_b, &object_b->transform_matrix);
                PedProcessForces(object_b, object_a, force->field_0xc, pImpulses[i], &world_pos);
            }
        }
        if (total > 0.06f) {
            if (object_a != NULL && object_a->flags_0x238 == 0x10) {
                QueueDroneCrush(object_a, count, points_a, &force_a);
                BrMatrix34ApplyV(&world_force, &force_a, &object_a->transform_matrix);
                BrMatrix34ApplyP(&world_pos, &pos_a, &object_a->transform_matrix);
                BrVector3Scale(&world_force, &world_force, WORLD_SCALE_D);
                force_in_world = 1;
                CrashNoise(&world_force, &world_pos, 0);
            }
            if (object_b != NULL && object_b->flags_0x238 == 0x10) {
                QueueDroneCrush(object_b, count, points_b, &force_b);
                BrMatrix34ApplyV(&world_force, &force_b, &object_b->transform_matrix);
                BrMatrix34ApplyP(&world_pos, &pos_b, &object_b->transform_matrix);
                BrVector3Scale(&world_force, &world_force, WORLD_SCALE_D);
                force_in_world = 1;
                CrashNoise(&world_force, &world_pos, 0);
            }
        }
        if (total > 0.001f && ((object_a != NULL && object_a->flags_0x238 == 0x40) || (object_b != NULL && object_b->flags_0x238 == 0x40))) {
            HitAShatOutMine(object_a, object_b, total);
        }
        if (gPinball_factor != 0.0f && object_b == NULL && total > 0.0002f) {
            if (!force_in_world) {
                BrMatrix34ApplyV(&world_force, &force_a, &object_a->transform_matrix);
                BrVector3Scale(&world_force, &world_force, WORLD_SCALE_D);
#if defined(_MSC_VER) && _MSC_VER >= 1400
#pragma warning(pop)
#endif
            }
            pinball_v.v[0] = world_force.v[0] * gPinball_factor / object_a->M * gFLOAT_0058f6a8;
            pinball_v.v[1] = world_force.v[1] * gPinball_factor / object_a->M * gFLOAT_0058f6a8;
            pinball_v.v[2] = world_force.v[2] * gPinball_factor / object_a->M * gFLOAT_0058f6a8;
            ts = BrVector3LengthSquared(&pinball_v);
            if (ts > 500.0f) {
                BrVector3Scale(&pinball_v, &pinball_v, 500.0f / ts);
            }
            BrVector3Accumulate(&object_a->v, &pinball_v);
            if (BrVector3LengthSquared(&pinball_v) > 1.0f) {
                if (object_a != NULL && car_a != NULL && object_a->flags_0x238 == 1 && car_a->driver == eDriver_local_human) {
                    DRS3StartSound(gCar_outlet, 9011);
                } else {
                    DRS3StartSound3D(gCar_outlet, 9011, (br_vector3*)object_a->actor->t.t.mat.m[3], &gZero_v__car, 1, 255, 0x10000, 0x10000);
                }
            }
        }
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x0041e310
// FUNCTION: CARMA2_SW 0x0041e340
int C2_HOOK_FASTCALL ProcessJointForcesCallBack(void* pArg1, void* pArg2, void* pArg3) {

    return 0;
}

// MultiFindFloorInBoxM

// MultiRayCastOnObjects

// MultiFindFloorInBoxBU

// FUNCTION: CARMA2_HW 0x0041e340
// FUNCTION: CARMA2_SW 0x0041e370
// FUNCTION: CARMA2_CHEAT 0x0041e5a0
void C2_HOOK_FASTCALL FindFace(br_vector3* pPosition, br_vector3* pDir, br_vector3* nor, br_scalar* t, br_material** material) {

    ActorFindFace(pPosition, pDir, gTrack_actor, nor, t, material, NULL);
}

// findfloor

// FUNCTION: CARMA2_HW 0x0041e480
// FUNCTION: CARMA2_SW 0x0041e4b0
int C2_HOOK_FASTCALL FindFloorInBoxBU(br_vector3* pPosition, br_vector3* pDirection, br_vector3* pNormal, br_scalar* pDistance, tPhysics_object* pObject) {
    br_vector3 nor2;
    br_vector3 collision_position;
    int i;
    int j;
    br_scalar dist;
    tFace_ref* face_ref;

    *pDistance = 2.f;
    i = pObject->box_face_start;
    face_ref = &gFace_list__car[i];
    for (; i < pObject->box_face_end; i++, face_ref++) {
        if (gEliminate_faces && (face_ref->flags & 0x80) != 0) {
            continue;
        }
        CheckSingleFace(face_ref, pPosition, pDirection, &nor2, &dist, &collision_position);
        if (dist < *pDistance) {
            *pDistance = dist;
            j = i;
            BrVector3Copy(pNormal, &nor2);
        }
    }
    if (*pDistance < 2.f) {
        i = gFace_list__car[j].material->identifier[0] - ('0' - 1);
        if (i >= 0 && i < 11) {
            return i;
        }
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x0041e580
// FUNCTION: CARMA2_SW 0x0041e5b0
// FUNCTION: CARMA2_CHEAT 0x0041e7e0
void C2_HOOK_FASTCALL CancelPendingCunningStunt(void) {
    gQuite_wild_end = 0;
    gQuite_wild_start = 0;
    gOn_me_wheels_start = 0;
    gWoz_upside_down_at_all = 0;
    gWild_start = 0;
}

// SetAmbientPratCam

void C2_HOOK_FASTCALL SetTextureBits(tCar_spec* pCar) {
    pCar->field_0x18cc = 0;
    if (pCar->keys.brake || (pCar->brake_force != 0.f && (float)fabs(pCar->collision_info->velocity_car_space.v[2]) > 1.0 / (2000.0 * WORLD_SCALE_D))) {
        pCar->field_0x18cc |= 0x4;
    }
    if (pCar->gear < 0 || (!(pCar != NULL && pCar->driver == eDriver_local_human) && pCar->collision_info->velocity_car_space.v[2] > 0.0f)) {
        pCar->field_0x18cc |= 0x8;
    }
}

// FUNCTION: CARMA2_HW 0x0041e5a0
// FUNCTION: CARMA2_SW 0x0041e5d0
// FUNCTION: CARMA2_CHEAT 0x0041e800
void C2_HOOK_FASTCALL MungeSomeOtherCarGraphics(void) {
    int i;
    tCar_spec* car;

    C2_HOOK_STATIC_ASSERT_STRUCT_OFFSET(tCar_spec, gear, 0x135c);

    for (i = 0; i < gNum_active_cars; i++) {
        car = gActive_car_list[i];
        if (car->car_master_actor->render_style != BR_RSTYLE_NONE && !gAction_replay_mode) {
            SetTextureBits(car);
        }
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// STUB: CARMA2_HW 0x0041e660
// STUB: CARMA2_SW 0x0041e690
// STUB: CARMA2_CHEAT 0x0041e8c0
void C2_HOOK_FASTCALL MungeCarGraphics(tU32 pFrame_period) {
    NOT_IMPLEMENTED();
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x0041f110
// FUNCTION: CARMA2_SW 0x0041f140
// FUNCTION: CARMA2_CHEAT 0x0041f370
void C2_HOOK_FASTCALL DoLODCarModels(void) {
    int i;
    int j;
    tCar_spec* car;
    float level;
    float factor;

    C2_HOOK_BUG_ON(REC2_ASIZE(gCar_simplification_factor) != 2);
    C2_HOOK_BUG_ON(REC2_ASIZE(gCar_simplification_factor[0]) != 5);

    for (i = 0; i < gNum_active_cars; i++) {
        car = gActive_car_list[i];
        if (car != NULL && car->driver > eDriver_oppo - 1 && car->car_master_actor->render_style != BR_RSTYLE_NONE) {
            level = Vector3DistanceSquared(&car->car_master_actor->t.t.translate.t, (br_vector3*)gCamera_to_world.m[3]);
            factor = gCar_simplification_factor[gGraf_spec_index][gCar_simplification_level];
            if (!(factor >= 0.001f)) {
                level = BR_SCALAR_MAX;
            } else {
                level /= factor;
            }
#ifdef REC2_SW
            if (gNet_mode != eNet_mode_none && (gNet_players[gIt_or_fox].car == car || NetPlayerFromCar(car)->field_0x80 != 0)) {
                level = 0.0f;
            }
#endif
            for (j = car->count_detail_levels - 1; j > 0; j--) {
                if (level > car->detail_levels[j]) {
                    break;
                }
            }
            if (j > 0) {
                int variant;

                variant = j;
                DRActorEnumRecurse(car->car_model_actor, SwitchCarModel, &variant);
                car->field_0xe18 = variant;
            } else if (!gAction_replay_mode && car->use_shell_model && car->shell_model != NULL) {
                DRActorEnumRecurse(car->car_model_actor, TurnOffNonGroovers, NULL);
                car->car_model_actor->type = BR_ACTOR_MODEL;
                car->car_model_actor->model = car->shell_model;
            }
        }
    }
}

// FUNCTION: CARMA2_HW 0x0041f280
// FUNCTION: CARMA2_SW 0x0041f300
// FUNCTION: CARMA2_CHEAT 0x0041f4e0
intptr_t C2_HOOK_CDECL TurnOffNonGroovers(br_actor* pActor, void* pData) {
    tUser_crush_data* crush_data = pActor->user;

    (void)pData;
    if (crush_data != NULL && crush_data->groove == NULL) {
        pActor->type = BR_ACTOR_NONE;
    }
    return 0;
}

// FUNCTION: CARMA2_HW 0x0041f2a0
// FUNCTION: CARMA2_SW 0x0041f320
// FUNCTION: CARMA2_CHEAT 0x0041f500
void C2_HOOK_FASTCALL DoComplexCarModels(void) {
    int i;
    tCar_spec* car;

    for (i = 0; i < gNum_active_cars; i++) {
        car = gActive_car_list[i];
        if (car != NULL && car->driver > 5) {
            SwitchCarModels(car, 0);
        }
    }
}

// FUNCTION: CARMA2_HW 0x0041f300
// FUNCTION: CARMA2_SW 0x0041f380
// FUNCTION: CARMA2_CHEAT 0x0041f560
void C2_HOOK_FASTCALL ResetCarScreens(void) {
    int cat;
    int car_count;
    int i;
    tCar_spec* the_car;

    for (cat = eVehicle_self; cat <= eVehicle_rozzer; cat++) {
        if (cat == eVehicle_self) {
            car_count = 1;
        } else {
            car_count = GetCarCount(cat);
        }
        for (i = 0; i < car_count; i++) {
            if (cat == eVehicle_self) {
                the_car = &gProgram_state.current_car;
            } else {
                the_car = GetCarSpec(cat, i);
            }
            the_car->collision_info->last_special_volume = NULL;
        }
    }
    MungeCarGraphics(gFrame_period);
}

// FUNCTION: CARMA2_HW 0x0041f360
// FUNCTION: CARMA2_SW 0x0041f3e0
void C2_HOOK_FASTCALL ToggleCarToCarCollisions(void) {

    gCar_car_collisions = !gCar_car_collisions;
    if (gCar_car_collisions) {
        NewTextHeadupSlot(4, 0, 3000, -4, "Car Car Collisions");
    } else {
        NewTextHeadupSlot(4, 0, 3000, -4, "Ghost Cars");
    }
}

// FUNCTION: CARMA2_HW 0x0041f3b0
// FUNCTION: CARMA2_SW 0x0041f430
void C2_HOOK_FASTCALL SwapCar(void) {
}

// FUNCTION: CARMA2_HW 0x0041f3c0
// FUNCTION: CARMA2_SW 0x0041f440
void C2_HOOK_FASTCALL AdjustDownForce(void) {
    char s[100];
    tCar_spec* c;

    c = gCar_to_view;
    c->downforce_to_weight += 50.f;
    if (c->downforce_to_weight > 2000.f) {
        c->downforce_to_weight = 50.f;
    }
    if (c->downforce_to_weight > 300.f) {
        c->downforce_to_weight = 2000.f;
    }
    sprintf(s, "DownForceSpeed %f", c->downforce_to_weight);
    NewTextHeadupSlot(4, 0, 1500, -4, s);
}

// FUNCTION: CARMA2_HW 0x0041f450
// FUNCTION: CARMA2_SW 0x0041f4d0
void C2_HOOK_FASTCALL FreezeMechanics(void) {

    gFreeze_mechanics = !gFreeze_mechanics;
    if (gFreeze_mechanics) {
        NewTextHeadupSlot(4, 0, 3000, -4, "Mechanics Frozen");
    } else {
        NewTextHeadupSlot(4, 0, 3000, -4, "Thawed Mechanics");
    }
}

// FlyCar

// FUNCTION: CARMA2_HW 0x0041fbe0
// FUNCTION: CARMA2_SW 0x0041fc60
// FUNCTION: CARMA2_CHEAT 0x0041fe40
float C2_HOOK_FASTCALL GetCarOverallBoundsMinY(const tCar_spec* pCar_spec) {
    float rear;
    float rear_susp;
    float rear_min;
    float front_min;
    float min_value;

    rear = pCar_spec->wpos[0].v[1];
    rear_susp = pCar_spec->susp_height[0];
    rear_min = rear - rear_susp;
    front_min = pCar_spec->wpos[2].v[1] - pCar_spec->susp_height[1];

    rear_min = rear_min / WORLD_SCALE;
    front_min = front_min / WORLD_SCALE;
    min_value = pCar_spec->collision_info->bb1.min.v[1];

    if (rear_min < front_min && rear_min < min_value) {
        return rear_min;
    }
    if (front_min < min_value) {
        return front_min;
    }
    return min_value;
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// STUB: CARMA2_HW 0x0041fc60
// STUB: CARMA2_SW 0x0041fce0
// STUB: CARMA2_CHEAT 0x0041fec0
void C2_HOOK_FASTCALL SetCarSuspGiveAndHeight(tCar_spec* pCar, float pFront_give_factor, float pRear_give_factor, float pDamping_factor, float pExtra_front_height, float pExtra_rear_height) {
    NOT_IMPLEMENTED();
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// FUNCTION: CARMA2_HW 0x0041fe50
// FUNCTION: CARMA2_SW 0x0041fed0
// FUNCTION: CARMA2_CHEAT 0x004200b0
int C2_HOOK_FASTCALL TestForCarInSensiblePlace(tCar_spec* pCar_spec, br_vector3* pVec3) {
    int r;

    if (!gProgram_state.racing) {
        return 1;
    }
    gTesting_car_for_sensible_place = 1;
    r = TestForObjectInSensiblePlace(pCar_spec->collision_info,
        gPHIL_list_collision_infos,
        pVec3,
        &gWorld_callbacks);
    gTesting_car_for_sensible_place = 0;
    return r;
}

// FUNCTION: CARMA2_HW 0x0041ff00
// FUNCTION: CARMA2_SW 0x0041ff80
tNon_car_spec* C2_HOOK_FASTCALL PullActorFromWorld(br_actor* pActor) {
    if (!gPHIL_doing_physics && !gTesting_car_for_sensible_place) {
        return NULL;
    } else {
        return DoPullActorFromWorld(pActor);
    }
}

#ifdef REC2_MATCHING
#pragma auto_inline(off)
#endif

// STUB: CARMA2_HW 0x0041ff20
// STUB: CARMA2_SW 0x0041ffa0
tNon_car_spec* C2_HOOK_FASTCALL DoPullActorFromWorld(br_actor* pActor) {
    NOT_IMPLEMENTED();
    return NULL;
}

#ifdef REC2_MATCHING
#pragma auto_inline(on)
#endif

// PipeNonCarObject

// PipeNonCars

// CheckForDeAttachmentOfNonCars

// FUNCTION: CARMA2_HW 0x004207e0
// FUNCTION: CARMA2_SW 0x00420860
// FUNCTION: CARMA2_CHEAT 0x00420a40
void C2_HOOK_FASTCALL AdjustNonCar(br_actor* pActor, const br_matrix34* pMatrix) {
    tU8 column_x;
    tU8 column_z;
    br_actor* parent;

    BrMatrix34Copy(&pActor->t.t.mat, pMatrix);
    if (pActor->parent == gNon_track_actor) {
        return;
    }
    XZToColumnXZ(&column_x, &column_z, pActor->t.t.mat.m[3][0], pActor->t.t.mat.m[3][2], &gProgram_state.track_spec);
    parent = gProgram_state.track_spec.columns[column_z][column_x].actor_0x0;
    if (parent != pActor->parent && parent != NULL) {
        BrActorRemove(pActor);
        BrActorAdd(gProgram_state.track_spec.columns[column_z][column_x].actor_0x0, pActor);
    }
}

// FUNCTION: CARMA2_HW 0x00420880
// FUNCTION: CARMA2_SW 0x00420900
// FUNCTION: CARMA2_CHEAT 0x00420ae0
int C2_HOOK_FASTCALL GetPrecalculatedFacesUnderCar(tCar_spec* pCar, tFace_ref** pFace_refs) {

    if (pCar->collision_info->box_face_ref != gFace_num__car) {
        if (pCar->collision_info->box_face_ref != gFace_num__car - 1 || pCar->collision_info->box_face_start <= gFace_count) {
            return 0;
        }
    }
    *pFace_refs = &gFace_list__car[pCar->collision_info->box_face_start];
    return pCar->collision_info->box_face_end - pCar->collision_info->box_face_start;
}

// FUNCTION: CARMA2_HW 0x004208f0
// FUNCTION: CARMA2_SW 0x00420970
// FUNCTION: CARMA2_CHEAT 0x00420b50
void C2_HOOK_FASTCALL TurnOnNonCar(int pIndex) {
    gProgram_state.track_spec.non_car_list[pIndex]->render_style = BR_RSTYLE_FACES;
}

// FUNCTION: CARMA2_HW 0x00420900
// FUNCTION: CARMA2_SW 0x00420980
// FUNCTION: CARMA2_CHEAT 0x00420b60
void C2_HOOK_FASTCALL TurnOffNonCar(int pIndex) {
    gProgram_state.track_spec.non_car_list[pIndex]->render_style = BR_RSTYLE_NONE;
}
