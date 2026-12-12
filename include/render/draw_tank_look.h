/*
 * draw_tank_look.h - What the tank's painters share: the colours of the Sugar Plum Baron's tank, and the Look, the facts about the tank that decide how it
 * is painted this frame (read from the Tank by draw_tank.c, never changed by a painter). The pictures face right: x is right of the tank's middle and
 * `up` is up from its feet, so each painter is a function from those two numbers to a colour (TANK_NONE = nothing there).
 */
#ifndef BERNIE_DRAW_TANK_LOOK_H
#define BERNIE_DRAW_TANK_LOOK_H

#include <stdbool.h>
#include <stdint.h>

#define TANK_NONE 0u    /* (no colour: 0 is not used by any part, they are all lighter than black) */

#define TANK_PLUM          0x6b3a7a
#define TANK_PLUM_LIGHT    0x9a62a8
#define TANK_PLUM_SHEEN    0xc08cca
#define TANK_PLUM_DARK     0x452456
#define TANK_PLUM_DEEP     0x2e1840
#define TANK_CARAMEL       0xe0a040
#define TANK_CARAMEL_LIGHT 0xf6cf78
#define TANK_CARAMEL_LO    0xa8702a
#define TANK_STEEL         0x6a6480
#define TANK_STEEL_LIGHT   0x9c96b4
#define TANK_STEEL_SHEEN   0xd0cce2
#define TANK_STEEL_DARK    0x3e3a52
#define TANK_LICORICE      0x2a1f2e
#define TANK_LICORICE_HI   0x4c3d55
#define TANK_CANE_RED      0xe0303a
#define TANK_CANE_RED_HI   0xff6b6e
#define TANK_CANE_RED_LO   0x9c1c2e
#define TANK_CANE_WHITE    0xfff6ea
#define TANK_CANE_WHITE_LO 0xd9c4bd
#define TANK_MINT          0x8fe3b0
#define TANK_MINT_LIGHT    0xd8ffe8
#define TANK_MINT_DARK     0x3fae78
#define TANK_CORE_HOT      0xfff0b0
#define TANK_CORE_MID      0xff9a3a
#define TANK_CORE_EDGE     0xff4a6a
#define TANK_ICING         0xfff0f6
#define TANK_ICING_SHADE   0xf3b7d0
#define TANK_ICING_DARK    0xc9709a
#define TANK_SOOT          0x1c1420
#define TANK_OUTLINE       0x23102c

/* Whether (x, up) lies in the ellipse of half-width rx and half-height ry round (cx, cy). */
static inline bool tank_in_ellipse(int x, int up, int cx, int cy, int rx, int ry)
{
    const float a = (float)(x - cx) / (float)rx;
    const float b = (float)(up - cy) / (float)ry;
    return a * a + b * b <= 1.0f;
}

/* What the Baron's face is doing: he is a villain with feelings. */
typedef enum TankFace {
    TANK_FACE_SCOWL,        /* awake and sure of himself */
    TANK_FACE_BLINK,        /* the same, with his eyes shut for a moment */
    TANK_FACE_ROAR,         /* charging: teeth bared */
    TANK_FACE_ALARM,        /* the core is open: eyes wide, mouth an O, a drop of sweat */
    TANK_FACE_PAIN,         /* hit: eyes screwed shut */
    TANK_FACE_DIZZY,        /* blowing apart: crossed eyes, tongue out */
    TANK_FACE_SLEEP,        /* before the fight: dozing, with a Z */
    TANK_FACE_COUNT
} TankFace;

typedef struct TankLook {
    bool open;          /* the core is open */
    bool awake;         /* the engine runs: lamps lit, the stacks puff */
    float glow;         /* 0..1: how bright the core flickers */
    int tread;          /* the tracks' tread offset */
    int phase;          /* 1..3: the damage it shows */
    TankFace face;
    int bob;            /* 0 or 1: how far the turret and the Baron rise as the engine shudders */
    int lean;           /* -1, 0, +1: the turret and the Baron sway toward the way it moves (in the picture's own x: right = forward) */
    int blink;          /* 0..7: the Z of its sleep, the lamp's flash, the pennant's two frames */
    int hat_lift;       /* px the Baron's hat has jumped up (his death throes) */
} TankLook;

#endif /* BERNIE_DRAW_TANK_LOOK_H */
