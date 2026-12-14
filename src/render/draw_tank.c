/*
 * draw_tank.c - The Sugar Plum Baron's Cannon Tank (see draw_tank.h): the hull, tracks, turret and barrel, with the Baron (draw_tank_baron.c) and the reactor (draw_tank_core.c)
 * painted in; its shells and their bursts.
 */
#include "render/draw_tank.h"

#include <math.h>
#include <stdlib.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "npc/freeze.h"
#include "render/draw_frozen.h"
#include "render/draw_tank_baron.h"
#include "render/draw_tank_core.h"
#include "render/draw_util.h"

#define NONE TANK_NONE

#define SHELL_BODY   0xe0a040
#define SHELL_DARK   0x8a4f20
#define GOO          0xffc4e2
#define GOO_SHADE    0xe58ab6
#define GOO_DARK     0xa8487a

/* The picture's geometry (x right of the middle, up from the feet; the box the game uses is 56 x 34 with its feet at up 0). */
#define TRACK_TOP      8        /* the tracks fill up 0..8 */
#define WHEEL_COUNT    5
#define WHEEL_STEP     11
#define WHEEL_FIRST_X  (-22)
#define SKIRT_TOP      11       /* the icing skirt over the tracks: up 9..11 */
#define HULL_BOTTOM    12
#define HULL_TOP       23
#define RING_BOTTOM    24       /* the turret's ring: up 24..25 */
#define RING_TOP       25
#define DOME_UP        25       /* the turret's dome: its middle row */
#define DOME_MID_X     8
#define DOME_RX        12
#define DOME_RY        8
#define RIM_BOTTOM     31       /* the Baron's hatch: a rim, up 31..32, x 0..13 */
#define RIM_TOP        32
#define RIM_FROM       0
#define RIM_TO         13
#define BARREL_FROM    21
#define BARREL_TO      33
#define BARREL_BOTTOM  25       /* 7 rows round up 28, where its shells leave (MUZZLE_UP in npc/tank.c) */
#define BARREL_TOP     31
#define BRAKE_FROM     34
#define BRAKE_TO       38
#define MANTLET_FROM   14
#define MANTLET_TO     20
#define ANTENNA_X      (-25)
#define ANTENNA_TOP    44
#define STACK_X        (-23)
#define BEACON_UP      36

static uint32_t mix_white(uint32_t rgb, float t);
static uint32_t mix_black(uint32_t rgb, float t);

/* How much of its colour a wreck loses: scorched, not black (it must still read as the same tank). */
#define WRECK_SCORCH 0.42f

/* One of the road wheels: a gumdrop with a bolt that turns as the tank moves. */
static uint32_t wheel(const TankLook *look, int x, int up, int index)
{
    static const uint32_t k_ramp[4][3] = {
        { TANK_MINT_LIGHT, TANK_MINT, TANK_MINT_DARK },
        { 0xffd0de, 0xff8aa8, 0xc2527a },
        { TANK_CARAMEL_LIGHT, TANK_CARAMEL, TANK_CARAMEL_LO },
        { 0xe0d0ff, 0xb89af0, 0x7a5fb8 }
    };
    static const int k_bolt_x[4] = { 1, 0, -1, 0 };
    static const int k_bolt_up[4] = { 0, 1, 0, -1 };
    const int cx = WHEEL_FIRST_X + index * WHEEL_STEP;
    const int dx = x - cx;
    const int dy = up - TRACK_TOP / 2;
    const int d2 = dx * dx + dy * dy;
    const uint32_t *ramp = k_ramp[index % 4];
    if (d2 > 13) {
        return NONE;
    }
    if (d2 == 0) {
        return TANK_LICORICE;                                                   /* the hub */
    }
    if (d2 == 1) {
        const int k = (look->tread >> 1) & 3;
        return (dx == k_bolt_x[k] && dy == k_bolt_up[k]) ? TANK_STEEL_SHEEN : ramp[2];
    }
    if (d2 >= 9) {
        return (dx >= 0 && dy >= 0) ? ramp[1] : ramp[2];                        /* the rim, lit from the upper right */
    }
    return dx + dy >= 2 ? ramp[0] : (dx + dy <= -2 ? ramp[2] : ramp[1]);
}

/* The track: links that run as it moves, round at both ends, and the wheels on it. */
static uint32_t tracks(const TankLook *look, int x, int up)
{
    if (up < 0 || up > TRACK_TOP || x < -27 || x > 27) {
        return NONE;
    }
    if (abs(x) > 22 && !tank_in_ellipse(x, up, x < 0 ? -22 : 22, TRACK_TOP / 2, 5, 5)) {
        return NONE;
    }
    for (int i = 0; i < WHEEL_COUNT; i++) {
        const uint32_t drop = wheel(look, x, up, i);
        if (drop != NONE) {
            return drop;
        }
    }
    const int k = (x + look->tread) & 3;
    if (up == TRACK_TOP) {
        return k == 0 ? TANK_SOOT : (k == 1 ? TANK_STEEL_DARK : TANK_LICORICE_HI);
    }
    if (up == 0) {
        return k >= 1 && k <= 2 ? TANK_LICORICE_HI : NONE;                      /* the cleats */
    }
    return up == 1 ? (k == 0 ? TANK_SOOT : TANK_LICORICE_HI) : TANK_LICORICE;
}

/* The icing skirt over the tracks: a piped band with drips, in front of the tracks' top. */
static uint32_t skirt(int x, int up)
{
    static const int k_drip[6] = { 1, 2, 3, 3, 2, 1 };
    if (up <= TRACK_TOP || up > SKIRT_TOP || x < -26 || x > 26) {
        return NONE;
    }
    const int depth = k_drip[(x + 27) % 6];
    const int below = SKIRT_TOP - up;                                           /* 0 = the band's top row */
    if (below < depth) {
        return below == 0 ? TANK_ICING : (below == depth - 1 ? TANK_ICING_DARK : TANK_ICING_SHADE);
    }
    return up == TRACK_TOP + 1 ? TANK_PLUM_DEEP : TANK_PLUM_DARK;
}

/* The emblem on the hull's side: a peppermint swirl in a caramel rim. */
static uint32_t emblem(int x, int up)
{
    const int dx = x + 7;
    const int dy = up - 15;
    const int d2 = dx * dx + dy * dy;
    if (d2 > 12) {
        return NONE;
    }
    if (d2 > 8) {
        return dx + dy > 0 ? TANK_CARAMEL_LIGHT : TANK_CARAMEL;
    }
    if (dx == 0 || dy == 0) {
        return TANK_CANE_WHITE;
    }
    return (dx > 0) == (dy > 0) ? TANK_CANE_RED : TANK_CANE_WHITE_LO;
}

/* The hull's side: plating in three tones, a caramel stripe, seams and rivets, a vent glowing behind its slots, the headlamp, the emblem and the marks of the fight. */
static uint32_t hull(const TankLook *look, int x, int up)
{
    const int right = 27 - (up - HULL_BOTTOM) * 5 / 11;
    const int left = -27 + (up >= 21 ? up - 20 : 0);
    if (up < HULL_BOTTOM || up > HULL_TOP || x < left || x > right) {
        return NONE;
    }
    if (up == HULL_TOP) {
        return TANK_PLUM_SHEEN;
    }
    uint32_t colour = up >= 21 ? TANK_PLUM_LIGHT : (up <= 13 ? TANK_PLUM_DARK : TANK_PLUM);
    if (up == 20) {
        colour = TANK_CARAMEL;                                                  /* the trim */
    } else if (up == 19) {
        colour = TANK_CARAMEL_LO;
    }
    if (x >= right - 1) {
        colour = TANK_PLUM_LIGHT;                                               /* the lit front edge */
    } else if (x <= left + 1) {
        colour = TANK_PLUM_DARK;                                                /* the shaded back edge */
    }
    if ((x == -15 || x == 3 || x == 15) && up != 19 && up != 20) {
        colour = TANK_PLUM_DARK;                                                /* panel seams */
    }
    if ((x == -16 || x == -14 || x == 2 || x == 4 || x == 14 || x == 16) && (up == 14 || up == 22)) {
        colour = TANK_CARAMEL_LO;                                               /* rivets */
    }
    if (x >= 6 && x <= 12 && up >= 13 && up <= 17) {                            /* an access hatch with a handle */
        if (x == 9 && up == 15) {
            return TANK_CARAMEL_LIGHT;
        }
        return (x == 6 || x == 12 || up == 13 || up == 17) ? (up == 13 || x == 12 ? TANK_PLUM_LIGHT : TANK_PLUM_DEEP) : TANK_PLUM_DARK;
    }
    const uint32_t badge = emblem(x, up);
    if (badge != NONE) {
        return badge;
    }
    if (x >= -24 && x <= -18 && (up == 13 || up == 15 || up == 17)) {           /* the engine's vent: slots with the fire behind them */
        return look->awake ? ((look->blink & 1) ? TANK_CORE_MID : TANK_CORE_EDGE) : TANK_STEEL_DARK;
    }
    if (x >= -25 && x <= -17 && up >= 12 && up <= 18) {
        return up == 12 || up == 18 || x == -25 || x == -17 ? TANK_STEEL : (up == 14 || up == 16 ? TANK_STEEL_DARK : TANK_STEEL_LIGHT);
    }
    if (x >= 21 && x <= 23 && up >= 14 && up <= 16) {                           /* the headlamp */
        return (x == 22 && up == 15) ? (look->awake ? TANK_CORE_HOT : TANK_ICING) : (look->awake ? TANK_CARAMEL_LIGHT : TANK_ICING_SHADE);
    }
    if (look->phase >= 2 && ((x == 17 && up == 15) || (x == 18 && up == 16) || (x == 19 && up == 15))) {
        return x == 18 ? TANK_STEEL_LIGHT : TANK_STEEL;                         /* a chip down to the metal */
    }
    if (look->phase >= 3) {
        if (x >= 6 && x <= 11 && up >= 21 && up <= 22 && ((x + up) & 1) == 0) {
            return TANK_SOOT;                                                   /* soot */
        }
        if (x == 8 - (up - 13) / 3 && up >= 13 && up <= 18) {
            return TANK_PLUM_DEEP;                                              /* a dent running down the plating */
        }
        if (x >= 18 && x <= 20 && up >= 21 && up <= 22) {
            return (x == 19) ? TANK_STEEL_LIGHT : TANK_STEEL;                   /* torn off to the metal */
        }
    }
    return colour;
}

/* The candy-cane exhaust stack on the rear deck, hooked forward at the top. */
static uint32_t stack(int x, int up)
{
    if ((x == STACK_X || x == STACK_X + 1) && up >= RING_BOTTOM && up <= 29) {
        return ((x + up) / 2) % 2 == 0 ? (x == STACK_X ? TANK_CANE_RED : TANK_CANE_RED_HI) : (x == STACK_X ? TANK_CANE_WHITE_LO : TANK_CANE_WHITE);
    }
    if (up == 30 && x >= STACK_X && x <= STACK_X + 3) {
        return x == STACK_X + 3 ? TANK_CANE_RED_LO : TANK_CANE_WHITE_LO;
    }
    if (up == 29 && x == STACK_X + 3) {
        return TANK_CANE_RED_LO;
    }
    return NONE;
}

/* The radio mast on the rear corner: a beacon, a gumdrop on its tip and the Baron's pennant, which flutters. */
static uint32_t mast(const TankLook *look, int x, int up)
{
    if (x == ANTENNA_X && up >= 22 && up <= ANTENNA_TOP) {
        if (up >= BEACON_UP && up <= BEACON_UP + 1) {
            return look->awake && (look->blink & 2) ? TANK_CANE_RED_HI : TANK_CANE_RED_LO;     /* the beacon: it flashes while the engine runs */
        }
        return up % 4 == 0 ? TANK_STEEL_SHEEN : TANK_STEEL_LIGHT;
    }
    if (x >= ANTENNA_X - 1 && x <= ANTENNA_X && up > ANTENNA_TOP && up <= ANTENNA_TOP + 2) {
        return up == ANTENNA_TOP + 2 ? TANK_CARAMEL_LIGHT : TANK_CARAMEL;
    }
    const int wave = (look->blink & 4) ? 0 : -1;
    const int row = ANTENNA_TOP - 1 + wave - up;                                /* 0..2 from the pennant's top */
    if (row >= 0 && row <= 2 && x < ANTENNA_X && x >= ANTENNA_X - 6 + row * 2) {
        return row == 0 ? TANK_CARAMEL : (x == ANTENNA_X - 3 && row == 1 ? TANK_ICING : TANK_PLUM_LIGHT);
    }
    return NONE;
}

/* The hatch's rim in front of the Baron's waist. */
static uint32_t rim(int x, int up)
{
    if (up < RIM_BOTTOM || up > RIM_TOP || x < RIM_FROM || x > RIM_TO) {
        return NONE;
    }
    if (up == RIM_TOP) {
        return (x == RIM_FROM || x == RIM_TO) ? NONE : TANK_STEEL_SHEEN;
    }
    return x % 5 == 2 ? TANK_CARAMEL : (x <= RIM_FROM + 1 ? TANK_STEEL_DARK : TANK_STEEL);
}

/* The cannon: a candy cane with a gold collar, a mint muzzle brake with slots, and the gun shield it comes out of. */
static uint32_t barrel(int x, int up)
{
    if (x >= BRAKE_FROM && x <= BRAKE_TO && up >= BARREL_BOTTOM - 2 && up <= BARREL_TOP + 2) {
        if ((x == BRAKE_FROM + 2 || x == BRAKE_TO - 1) && up >= BARREL_BOTTOM && up <= BARREL_TOP) {
            return TANK_MINT_DARK;                                              /* the slots */
        }
        return up >= BARREL_TOP ? TANK_MINT_LIGHT : (up <= BARREL_BOTTOM ? TANK_MINT_DARK : TANK_MINT);
    }
    if (x >= BARREL_FROM && x <= BARREL_TO && up >= BARREL_BOTTOM - 1 && up <= BARREL_TOP + 1) {
        if (x == 26 || x == 27) {
            return up >= BARREL_TOP ? TANK_CARAMEL_LIGHT : (up <= BARREL_BOTTOM ? TANK_CARAMEL_LO : TANK_CARAMEL);   /* the collar */
        }
        if (up < BARREL_BOTTOM || up > BARREL_TOP) {
            return NONE;
        }
        const bool red = ((x + up) / 3) % 2 == 0;
        if (up >= BARREL_TOP - 1) {
            return red ? TANK_CANE_RED_HI : TANK_CANE_WHITE;                    /* lit from above */
        }
        if (up <= BARREL_BOTTOM + 1) {
            return red ? TANK_CANE_RED_LO : TANK_CANE_WHITE_LO;
        }
        return red ? TANK_CANE_RED : TANK_CANE_WHITE;
    }
    if (x >= MANTLET_FROM && x <= MANTLET_TO && up >= 23 && up <= 33) {
        if ((up == 23 || up == 33) && (x == MANTLET_FROM || x == MANTLET_TO)) {
            return NONE;                                                        /* rounded corners */
        }
        if ((x == MANTLET_FROM + 1 || x == MANTLET_TO - 1) && (up == 25 || up == 31)) {
            return TANK_STEEL_DARK;                                             /* bolts */
        }
        return x >= MANTLET_TO - 1 ? TANK_CARAMEL_LIGHT : (x <= MANTLET_FROM + 1 ? TANK_CARAMEL_LO : TANK_CARAMEL);
    }
    return NONE;
}

/* The turret: a dome shaded from the upper right, with a seam, rivets and a gumdrop on its crown, and the ring it turns on. */
static uint32_t dome(int x, int up)
{
    if (up < DOME_UP || !tank_in_ellipse(x, up, DOME_MID_X, DOME_UP, DOME_RX, DOME_RY)) {
        return NONE;
    }
    const float u = (float)(x - DOME_MID_X) / (float)DOME_RX;
    const float v = (float)(up - DOME_UP) / (float)DOME_RY;
    const float lit = u * 0.6f + v * 0.5f;
    if (x == -1 && up >= DOME_UP + 1 && up <= DOME_UP + 4) {
        return TANK_PLUM_DARK;                                                  /* a seam */
    }
    if ((x == 1 || x == 11) && up == DOME_UP + 2) {
        return TANK_CARAMEL_LO;                                                 /* rivets */
    }
    return lit > 0.7f ? TANK_PLUM_SHEEN : (lit > 0.3f ? TANK_PLUM_LIGHT : (lit < -0.3f ? TANK_PLUM_DARK : TANK_PLUM));
}

static uint32_t ring(int x, int up)
{
    if (up < RING_BOTTOM || up > RING_TOP || x < -5 || x > 21) {
        return NONE;
    }
    if (x == -5 || x == 21) {
        return up == RING_TOP ? NONE : TANK_CARAMEL_LO;                         /* the ends are rounded */
    }
    return up == RING_TOP ? (x % 6 == 1 ? TANK_CARAMEL_LO : TANK_CARAMEL_LIGHT) : TANK_CARAMEL_LO;
}

/* The colour of the picture's pixel (x right of the middle, up from its feet); NONE outside. The picture faces right. Front to back: the turret
 * group (rim, Baron, barrel, dome), which sways and rises, then the reactor, mast and stack, the hull, its icing skirt and the tracks. */
static uint32_t pixel_at(const TankLook *look, int x, int up)
{
    const int tx = x - look->lean;
    const int tup = up - look->bob;
    uint32_t colour = rim(tx, tup);
    if (colour == NONE) {
        colour = tank_baron_pixel(look, x, up);
    }
    if (colour == NONE) {
        colour = barrel(tx, tup);
    }
    if (colour == NONE) {
        colour = dome(tx, tup);
    }
    if (colour == NONE) {
        colour = ring(x, up);
    }
    if (colour == NONE) {
        colour = tank_core_pixel(look, x, up);
    }
    if (colour == NONE) {
        colour = mast(look, x, up);
    }
    if (colour == NONE) {
        colour = stack(x, up);
    }
    if (colour == NONE) {
        colour = skirt(x, up);
    }
    if (colour == NONE) {
        colour = hull(look, x, up);
    }
    return colour != NONE ? colour : tracks(look, x, up);
}

static uint32_t mix_black(uint32_t rgb, float t)
{
    const float keep = 1.0f - t;
    const float r = (float)((rgb >> 16) & 0xff) * keep;
    const float g = (float)((rgb >> 8) & 0xff) * keep;
    const float b = (float)(rgb & 0xff) * keep;
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static uint32_t mix_white(uint32_t rgb, float t)
{
    const float r = (float)((rgb >> 16) & 0xff);
    const float g = (float)((rgb >> 8) & 0xff);
    const float b = (float)(rgb & 0xff);
    return ((uint32_t)(r + (255.0f - r) * t) << 16) | ((uint32_t)(g + (255.0f - g) * t) << 8) | (uint32_t)(b + (255.0f - b) * t);
}

/* The Baron's face for what the tank is doing. */
static TankFace face_of(const Tank *tank, float time)
{
    if (tank->flash > 0.0f) {
        return TANK_FACE_PAIN;
    }
    switch (tank->mode) {
    case TANK_ASLEEP:
        return TANK_FACE_SLEEP;
    case TANK_CHARGING:
        return TANK_FACE_ROAR;
    case TANK_VENTING:
        return TANK_FACE_ALARM;
    case TANK_RECOVERING:
        return TANK_FACE_PAIN;
    case TANK_DYING:
    case TANK_WRECKED:
        return TANK_FACE_DIZZY;
    default:
        return ((int)floorf(time * 10.0f) % 30) == 0 ? TANK_FACE_BLINK : TANK_FACE_SCOWL;
    }
}

void draw_tank_at(SDL_Renderer *renderer, const Tank *tank, int sx, int sy, float time)
{
    const bool wreck = tank->mode == TANK_WRECKED;          /* left where it died: its lights out, its core blown open, scorched, and still */
    const bool awake = tank->mode != TANK_ASLEEP && tank->mode != TANK_DYING && !wreck;
    TankLook look = { .open = tank->mode == TANK_VENTING || wreck, .awake = awake, .glow = wreck ? 0.0f : 0.5f + 0.5f * sinf(time * 14.0f),
                      .tread = (int)floorf(tank->pos.x / 3.0f), .phase = tank_phase(tank), .face = face_of(tank, time),
                      .bob = awake ? ((int)floorf(time * 11.0f) & 1) : 0,
                      .lean = tank->mode == TANK_CHARGING ? 1 : (tank->mode == TANK_BACKING ? -1 : 0),
                      .blink = wreck ? 0 : (int)floorf(time * 6.0f) & 7 };
    float flash = tank->flash > 0.0f && ((int)(tank->flash * 16.0f) & 1) ? 0.75f : 0.0f;
    const int dir = tank->facing < 0 ? -1 : 1;
    int shake_x = 0;
    int shake_y = 0;
    if (tank->mode == TANK_DYING) {
        const int s = (int)floorf(time * 40.0f);
        shake_x = (s % 3) - 1;
        shake_y = ((s / 2) % 2);
        flash = (s % 4 < 2) ? 0.5f : 0.0f;
        look.hat_lift = (s / 3) % 2 ? 2 : 0;
    }
    const float frozen = freeze_amount(tank->frozen);
    const SDL_Rect box = { sx - TANK_REACH_X, sy - TANK_REACH_UP, 2 * TANK_REACH_X + 1, TANK_REACH_UP + 3 };
    if (frozen > 0.0f) {
        frost_begin(box.x, box.y, frozen, (float)sx);
    }
    const int jolt = tank->mode == TANK_BACKING ? (int)floorf(0.5f + sinf(time * 30.0f)) : 0;
    for (int dy = -TANK_REACH_UP; dy <= 0; dy++) {
        for (int dx = -TANK_REACH_X; dx <= TANK_REACH_X; dx++) {
            const int x = dx * dir;
            const int up = -dy;
            const uint32_t body = pixel_at(&look, x, up);
            uint32_t colour = body;
            if (body == NONE) {
                const bool edge = pixel_at(&look, x - 1, up) != NONE || pixel_at(&look, x + 1, up) != NONE || pixel_at(&look, x, up - 1) != NONE || pixel_at(&look, x, up + 1) != NONE;
                if (!edge) {
                    continue;
                }
                colour = TANK_OUTLINE;
            } else if (flash > 0.0f) {
                colour = mix_white(colour, flash);
            } else if (wreck) {
                colour = mix_black(colour, WRECK_SCORCH);
            }
            fill_square(renderer, colour, sx + dx + shake_x, sy + dy + shake_y + jolt, 1);
        }
    }
    frost_end();
    if (frozen > 0.0f) {
        draw_frozen(renderer, box, frozen, (uint32_t)sx, (float)sy);
    }
}

/* A shell: a gumball bomb with a sooty trail and a spark on its fuse. */
static void draw_shell(SDL_Renderer *renderer, const TankShell *shell, int sx, int sy, float time)
{
    const float len = hypotf(shell->vel.x, shell->vel.y);
    const float ux = len > 0.0f ? shell->vel.x / len : 0.0f;
    const float uy = len > 0.0f ? shell->vel.y / len : 0.0f;
    for (int i = 4; i >= 1; i--) {
        fill_square(renderer, i % 2 == 0 ? TANK_STEEL : TANK_LICORICE_HI, sx - (int)lroundf(ux * (float)i * 3.0f), sy - (int)lroundf(uy * (float)i * 3.0f), i > 2 ? 1 : 2);
    }
    fill_square(renderer, TANK_OUTLINE, sx - 4, sy - 3, 8);
    fill_square(renderer, TANK_OUTLINE, sx - 3, sy - 4, 6);
    fill_square(renderer, SHELL_BODY, sx - 3, sy - 3, 6);
    fill_square(renderer, SHELL_DARK, sx - 3, sy + 1, 6);
    fill_square(renderer, 0xfff0b0, sx - 1, sy - 2, 2);
    fill_square(renderer, ((int)(time * 20.0f) & 1) ? TANK_CORE_HOT : TANK_CORE_MID, sx + (ux > 0.0f ? -4 : 3), sy - 5, 2);      /* the fuse's spark */
}

/* A burst: a splash of syrupy goo that sinks and thins. */
static void draw_burst(SDL_Renderer *renderer, const TankShell *shell, int sx, int sy)
{
    const float life = 1.0f - shell->age / TANK_SHELL_BURST_TIME;
    const int half = (int)(TANK_SHELL_BURST_WIDTH / 2.0f * (1.0f - 0.2f * life));
    const int height = 2 + (int)(7.0f * life);
    for (int row = 0; row < height; row++) {
        const int w = half - row * 2;
        if (w <= 0) {
            break;
        }
        fill_row(renderer, sx - w, sy - 1 - row, 2 * w, row == height - 1 ? GOO : (row % 2 == 0 ? GOO_SHADE : GOO));
        fill_square(renderer, GOO_DARK, sx - w, sy - 1 - row, 1);
        fill_square(renderer, GOO_DARK, sx + w - 1, sy - 1 - row, 1);
    }
}

void draw_tank(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    const Tank *tank = &game->tank;
    if (!tank->present) {
        return;
    }
    const int sx = origin_x + to_pixel(tank->pos.x + TANK_WIDTH / 2.0f);
    if (sx > -TANK_REACH_X - 2 && sx < view_w + TANK_REACH_X + 2) {         /* (a wreck is drawn as long as it is on the screen: it is never taken away) */
        draw_tank_at(renderer, tank, sx, to_pixel(tank->pos.y + TANK_HEIGHT), time);
    }
    for (int i = 0; i < MAX_TANK_SHELLS; i++) {
        const TankShell *shell = &tank->shells[i];
        const int x = origin_x + to_pixel(shell->pos.x);
        if (!shell->active || x < -30 || x > view_w + 30) {
            continue;
        }
        if (shell->bursting) {
            draw_burst(renderer, shell, x, to_pixel(shell->pos.y + TANK_SHELL_SIZE / 2.0f));
        } else {
            draw_shell(renderer, shell, x, to_pixel(shell->pos.y), time);
        }
    }
}
