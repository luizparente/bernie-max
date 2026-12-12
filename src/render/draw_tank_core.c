/*
 * draw_tank_core.c - The Cannon Tank's reactor (see draw_tank_core.h).
 */
#include "render/draw_tank_core.h"

#include <stdlib.h>

#define COLLAR_FROM  (-19)
#define COLLAR_TO    (-4)
#define COLLAR_ROWS  4
#define DOME_RX      7
#define DOME_RY      11
#define ORB_UP       (CORE_BASE_UP + 8)
#define ORB_RADIUS   6
#define PETAL_ROWS   10

/* The collar the reactor sits in: a hazard-striped ring with a bright lip. */
static uint32_t collar(int x, int up)
{
    if (up < CORE_BASE_UP || up >= CORE_BASE_UP + COLLAR_ROWS || x < COLLAR_FROM || x > COLLAR_TO) {
        return TANK_NONE;
    }
    if (up == CORE_BASE_UP + COLLAR_ROWS - 1) {
        return TANK_STEEL_LIGHT;
    }
    if (up == CORE_BASE_UP && (x == COLLAR_FROM || x == COLLAR_TO)) {
        return TANK_NONE;                                                       /* the corners are rounded off */
    }
    if (x == COLLAR_FROM) {
        return TANK_STEEL_DARK;
    }
    return ((x + up) / 2) % 2 == 0 ? TANK_CARAMEL : TANK_LICORICE;
}

/* The shut dome: shaded from the upper right, with panel seams, rivets and the scorching of the fight. */
static uint32_t dome(const TankLook *look, int x, int up)
{
    const int base = CORE_BASE_UP + COLLAR_ROWS;
    if (up < base || !tank_in_ellipse(x, up, CORE_MID_X, base - 1, DOME_RX, DOME_RY)) {
        return TANK_NONE;
    }
    const float u = (float)(x - CORE_MID_X) / (float)DOME_RX;
    const float v = (float)(up - (base - 1)) / (float)DOME_RY;
    const float lit = u * 0.7f + v * 0.4f;
    uint32_t colour = lit > 0.75f ? 0xffe9a8 : (lit > 0.3f ? TANK_CARAMEL_LIGHT : (lit < -0.35f ? 0x7a4a20 : (lit < 0.0f ? TANK_CARAMEL_LO : TANK_CARAMEL)));
    if (up == base + 2) {
        colour = (abs(x - CORE_MID_X) % 3 == 0) ? TANK_STEEL_SHEEN : TANK_STEEL_DARK;       /* the band round the dome, with its rivets */
    }
    const int dx = x - CORE_MID_X;
    const int dy = up - (base + 6);
    if (abs(dx) <= 2 && abs(dy) <= 2 && (dx == 0 || dy == 0 || (abs(dx) == 1 && abs(dy) == 1))) {
        colour = (dx == 0 && dy == 0) ? TANK_STEEL_SHEEN : ((dx == 0 || dy == 0) ? TANK_STEEL_LIGHT : TANK_STEEL_DARK);    /* the valve wheel on its top */
    }
    if (look->phase >= 2 && up >= base + 3 && up <= base + 4 && x >= CORE_MID_X - 6 && x <= CORE_MID_X - 4) {
        colour = TANK_SOOT;                                                     /* scorched */
    }
    if (look->phase >= 3 && x == CORE_MID_X + 2 + ((up - base) % 4) / 2 && up > base + 5) {
        colour = TANK_SOOT;                                                     /* cracked */
    }
    return colour;
}

/* The two armoured plates the dome folds back into: the lit one on the right. */
static uint32_t petal(int x, int up)
{
    const int rise = up - (CORE_BASE_UP + COLLAR_ROWS);
    if (rise < 0 || rise >= PETAL_ROWS) {
        return TANK_NONE;
    }
    const int left = CORE_MID_X - 6 - rise / 3;
    const int right = CORE_MID_X + 6 + rise / 3;
    if (x >= left - 2 && x <= left) {
        return x == left ? TANK_CARAMEL_LO : TANK_STEEL_DARK;
    }
    if (x >= right && x <= right + 2) {
        return x == right ? TANK_CARAMEL : TANK_STEEL_LIGHT;
    }
    return TANK_NONE;
}

static const int k_spark_x[6] = { -8, 7, -4, 9, 3, -9 };
static const int k_spark_up[6] = { 5, 4, 9, 8, 10, 8 };

/* The molten core in its cradle, hotter in the middle and swelling as it flickers, throwing off sparks. */
static uint32_t molten(const TankLook *look, int x, int up)
{
    const int dx = x - CORE_MID_X;
    const int dy = up - ORB_UP;
    const int swell = look->glow > 0.5f ? 4 : 0;
    const int d2 = dx * dx + dy * dy;
    const int base = CORE_BASE_UP + COLLAR_ROWS;
    if (up == base || up == base + 1) {
        if (abs(dx) <= 5 - (up - base)) {
            return up == base ? TANK_CARAMEL_LO : TANK_CARAMEL;                 /* the cradle */
        }
    }
    if (up > base + 1 && d2 <= ORB_RADIUS * ORB_RADIUS + swell) {
        return d2 <= 4 + swell ? TANK_CORE_HOT : (d2 <= 16 + swell ? TANK_CORE_MID : TANK_CORE_EDGE);
    }
    for (int i = 0; i < 3; i++) {
        const int k = (look->blink / 2 + i * 2) % 6;
        if (x == CORE_MID_X + k_spark_x[k] && up == ORB_UP + k_spark_up[k]) {
            return i == 0 ? TANK_CORE_HOT : TANK_CORE_MID;                      /* sparks thrown off it */
        }
    }
    return TANK_NONE;
}

uint32_t tank_core_pixel(const TankLook *look, int x, int up)
{
    if (look->open) {
        const uint32_t core = molten(look, x, up);
        if (core != TANK_NONE) {
            return core;
        }
        const uint32_t plate = petal(x, up);
        if (plate != TANK_NONE) {
            return plate;
        }
        return collar(x, up);
    }
    const uint32_t shut = dome(look, x, up);
    return shut != TANK_NONE ? shut : collar(x, up);
}
