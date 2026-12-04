/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * Copyright 2022-2026 rec2 developers
 */

#include "quat.h"

#include "matrix34.h"
#include "matrix4.h"

#include "c2_math.h"

#define M(x, y) mat->m[x][y]
#define M_DIAG(x) (((br_scalar*)mat->m)[4*(x)])
#define Q_EL(e) (((br_scalar*)&(q->x))[(e)])

// FUNCTION: CARMA2_HW 0x005355e0
// FUNCTION: CARMA2_SW 0x00530c80
// FUNCTION: CARMA2_CHEAT 0x0053b1d0
br_quat* C2_HOOK_CDECL BrQuatMul(br_quat* q, const br_quat* l, const br_quat* r) {
    br_scalar x1, x2, x3, x4, x5, x6, x7, x8;
    br_scalar s, t;

    x1 = (l->z - l->y) * (r->y - r->z);
    x2 = (l->w + l->x) * (r->w + r->x);
    x3 = (l->w - l->x) * (r->y + r->z);
    x4 = (l->z + l->y) * (r->w - r->x);

    x5 = (l->z - l->x) * (r->x - r->y);
    x6 = (l->z + l->x) * (r->x + r->y);
    x7 = (l->w + l->y) * (r->w - r->z);
    x8 = (l->w - l->y) * (r->w + r->z);

    s = x6 + x7 + x8;
    t = (x5 + s) / 2;

    q->w = x1 + t - x6;
    q->x = x2 + t - s;
    q->y = x3 + t - x8;
    q->z = x4 + t - x7;
    return q;
}

// FUNCTION: CARMA2_HW 0x00535710
// FUNCTION: CARMA2_SW 0x00530db0
// FUNCTION: CARMA2_CHEAT 0x0053b300
br_quat* C2_HOOK_CDECL BrQuatNormalise(br_quat* q, const br_quat* qq) {
    br_scalar s;

    s = 1.0f / (br_scalar)sqrt(BR_SQR(qq->x) + BR_SQR(qq->y) + BR_SQR(qq->z) + BR_SQR(qq->w));
    q->x = qq->x * s;
    q->y = qq->y * s;
    q->z = qq->z * s;
    q->w = qq->w * s;
    return q;
}

// FUNCTION: CARMA2_HW 0x00535790
// FUNCTION: CARMA2_SW 0x00530e30
// FUNCTION: CARMA2_CHEAT 0x0053b380
br_quat* C2_HOOK_CDECL BrQuatInvert(br_quat* q, const br_quat* qq) {

    q->x = -qq->x;
    q->y = -qq->y;
    q->z = -qq->z;
    q->w = (br_scalar)(+qq->w);
    return q;
}

// FUNCTION: CARMA2_HW 0x005357c0
// FUNCTION: CARMA2_SW 0x00530e60
// FUNCTION: CARMA2_CHEAT 0x0053b3b0
br_quat* C2_HOOK_CDECL BrQuatSlerp(br_quat* q, const br_quat* l, const br_quat* r, br_scalar a, br_int_16 spins) {
    int omega;
    int omega_spin;
    br_scalar s_omega;
    br_scalar c_omega;
    br_scalar scale_l;
    br_scalar scale_r;
    br_quat t;

    // Animating rotation with quaternion curves, Ken Shoemake,SIGGRAPH Computer Graphics, 19(3):245–254, 1985. doi:10.1145/325165.325242.
    c_omega = l->x * r->x + l->y * r->y + l->z * r->z + l->w * r->w;
    if (c_omega < 0) {
        t.x = -r->x;
        t.y = -r->y;
        t.z = -r->z;
        t.w = -r->w;
        c_omega = -c_omega;
    } else {
        t.x = r->x;
        t.y = r->y;
        t.z = r->z;
        t.w = r->w;
    }
    if ((1.0f - c_omega) > BR_SCALAR_EPSILON) {
        omega = BrRadianToAngle(acos(c_omega));
        omega_spin = omega + spins * BR_ANGLE_RAD(PI);
        s_omega = (br_scalar)sin(BrAngleToRadian((br_angle)omega));
        scale_l = (br_scalar)sin(BrAngleToRadian((br_angle)(omega - a * omega_spin))) / s_omega;
        scale_r = (br_scalar)sin(BrAngleToRadian((br_angle)(a * omega_spin))) / s_omega;
    } else {
        scale_l = 1.0f - a;
        scale_r = a;
    }
    q->x = scale_l * l->x + scale_r * t.x;
    q->y = scale_l * l->y + scale_r * t.y;
    q->z = scale_l * l->z + scale_r * t.z;
    q->w = scale_l * l->w + scale_r * t.w;
    return q;
}

// FUNCTION: CARMA2_HW 0x005359a0
// FUNCTION: CARMA2_SW 0x00531040
// FUNCTION: CARMA2_CHEAT 0x0053b590
br_matrix34* C2_HOOK_CDECL BrQuatToMatrix34(br_matrix34* mat, const br_quat* q) {
    br_scalar xs;
    br_scalar ys;
    br_scalar zs;
    br_scalar wx;
    br_scalar wy;
    br_scalar wz;
    br_scalar xx;
    br_scalar xy;
    br_scalar xz;
    br_scalar yy;
    br_scalar yz;
    br_scalar zz;

    zz = q->z + q->z;
    yy = q->y + q->y;
    zs = q->z * zz;
    xx = q->x + q->x;
    wx = q->w * xx;
    wy = q->w * yy;
    wz = q->w * zz;
    xy = q->x * yy;
    xz = q->x * zz;
    ys = q->y * yy;
    xs = q->x * xx;
    yz = q->y * zz;

    M(0, 0) = 1.0f - (ys + zs);
    M(1, 0) = xy - wz;
    M(2, 0) = xz + wy;
    M(0, 1) = xy + wz;
    M(1, 1) = 1.0f - (zs + xs);
    M(2, 1) = yz - wx;
    M(0, 2) = xz - wy;
    M(1, 2) = yz + wx;
    M(2, 2) = 1.0f - (xs + ys);
    M(3, 0) = 0.0f;
    M(3, 1) = 0.0f;
    M(3, 2) = 0.0f;

    return mat;
}

// FUNCTION: CARMA2_HW 0x00535ae0
// FUNCTION: CARMA2_SW 0x00531180
// FUNCTION: CARMA2_CHEAT 0x0053b6d0
br_quat* C2_HOOK_CDECL BrMatrix34ToQuat(br_quat* q, const br_matrix34* mat) {
    br_scalar tr;
    br_scalar s;
    int i;
    int j;
    int k;

    tr = M(0, 0) + M(1, 1) + M(2, 2);
    if (tr >= 0.0f) {
        s = (br_scalar)sqrt(tr + 1.0f);
        q->w = s / 2;
        s = 0.5f / s;
        q->x = (M(1, 2) - M(2, 1)) * s;
        q->y = (M(2, 0) - M(0, 2)) * s;
        q->z = (M(0, 1) - M(1, 0)) * s;
    } else {
        // GLOBAL: CARMA2_HW 0x0066cc20
        // GLOBAL: CARMA2_SW 0x006673b0
        // GLOBAL: CARMA2_CHEAT 0x006744d0
        static int n[] = { 1, 2, 0 };

        i = 0;
        if (M(1, 1) > M(0, 0)) {
            i = 1;
        }
        if (M(2, 2) > M(i, i)) {
            i = 2;
        }
        j = n[i];
        k = n[j];
        s = (br_scalar)sqrt(M(i, i) - (M(j, j) + M(k, k)) + 1.0f);
        Q_EL(i) = s / 2;
        s = 0.5f / s;
        q->w = (M(j, k) - M(k, j)) * s;
        Q_EL(j) = (M(i, j) + M(j, i)) * s;
        Q_EL(k) = (M(i, k) + M(k, i)) * s;
    }
    return q;
}

// FUNCTION: CARMA2_HW 0x00535c70
// FUNCTION: CARMA2_SW 0x00531310
// FUNCTION: CARMA2_CHEAT 0x0053b860
br_matrix4* C2_HOOK_CDECL BrQuatToMatrix4(br_matrix4* mat, const br_quat* q) {
    br_matrix34 tmp;

    BrQuatToMatrix34(&tmp, q);
    BrMatrix4Copy34(mat, &tmp);
    return mat;
}

// FUNCTION: CARMA2_HW 0x00535ca0
// FUNCTION: CARMA2_SW 0x00531340
// FUNCTION: CARMA2_CHEAT 0x0053b890
br_quat* C2_HOOK_CDECL BrMatrix4ToQuat(br_quat* q, const br_matrix4* mat) {
    br_matrix34 tmp;

    BrMatrix34Copy4(&tmp, mat);
    return BrMatrix34ToQuat(q, &tmp);
}
