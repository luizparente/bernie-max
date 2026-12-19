/*
 * skeleton_break.[ch] - A struck skeleton breaking into pieces and getting up again (see skeleton_break.h).
 */
#include "render/skeleton_break.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "render/paint.h"
#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/skeleton_parts.h"

#define PI_F 3.14159265f
#define CEILING_UP 50.0f            /* no piece's middle rises above this (a sword is 14 px long: the painters' box ends at 67 px over the feet) */
#define SPREAD_PX 21.0f             /* ...nor lands farther than this from where it stood... */
#define REACH_PX 24.0f              /* ...nor lies farther than this from its middle (the box is 48 px to each side) */
#define PIECE_SCALE 1.35f           /* the pieces are drawn this much bigger than the bones they were, so they read beside the figure at game scale */
#define BOUNCE 0.42f
#define FRICTION 0.62f
#define LYING_RATTLE 0.4f           /* seconds before the pieces fly back that they begin to shake */
#define RETURN_SNAP 0.12f           /* the last moment: the pieces are in place, the figure takes over in a flash */
#define STEEL_DARK 0x3a4a78
#define STEEL 0x6a7eb0
#define STEEL_LIT 0xaec0e8
#define WOOD 0x7a5a3a
#define WOOD_LIT 0xa88258
#define RUST 0xa6683a
#define BRASS 0xd9aa3c
#define FEATHER 0x3fb8c0

typedef enum Shape {
    SHAPE_SKULL,
    SHAPE_JAW,
    SHAPE_RIBS,
    SHAPE_SPINE,
    SHAPE_PELVIS,
    SHAPE_FEMUR,
    SHAPE_SHIN,
    SHAPE_ARM,
    SHAPE_FOREARM,
    SHAPE_HELMET,
    SHAPE_SWORD,
    SHAPE_BOW,
    SHAPE_QUIVER,
    SHAPE_CHAIN,
    SHAPE_COUNT
} Shape;

typedef struct Template {
    Shape shape;
    float x;                /* where it is on the standing figure */
    float up;
    float rest;             /* half its thickness: how high its middle is when it lies */
    float lift;             /* how hard it is thrown up (1 = the common throw) */
    float reach;            /* how hard it is thrown ahead (1 = the common throw) */
} Template;

/* Every skeleton has these eleven; each kind adds what it carries. */
static const Template k_common[] = {
    { SHAPE_SKULL, 1.5f, 31.5f, 3.3f, 1.3f, 1.0f },
    { SHAPE_JAW, 2.5f, 28.2f, 1.3f, 1.0f, 1.2f },
    { SHAPE_RIBS, 0.0f, 23.5f, 2.6f, 1.0f, 0.7f },
    { SHAPE_SPINE, -0.5f, 17.5f, 1.2f, 0.9f, 0.5f },
    { SHAPE_PELVIS, 0.0f, 13.0f, 2.0f, 0.8f, 0.6f },
    { SHAPE_FEMUR, -2.4f, 8.8f, 1.1f, 0.7f, 0.9f },
    { SHAPE_FEMUR, 2.4f, 8.8f, 1.1f, 0.7f, 1.1f },
    { SHAPE_SHIN, -2.4f, 3.2f, 1.0f, 0.6f, 0.9f },
    { SHAPE_SHIN, 2.4f, 3.2f, 1.0f, 0.6f, 1.2f },
    { SHAPE_ARM, -4.5f, 23.0f, 0.9f, 1.0f, -0.8f },
    { SHAPE_FOREARM, 6.5f, 21.0f, 1.0f, 1.1f, 1.3f },
};
static const Template k_wanderer_extra[] = {
    { SHAPE_CHAIN, 7.0f, 18.0f, 1.2f, 1.0f, 1.4f },
};
static const Template k_swordsman_extra[] = {
    { SHAPE_HELMET, 1.5f, 34.0f, 2.8f, 1.3f, 0.8f },
    { SHAPE_SWORD, 12.0f, 21.0f, 1.0f, 1.0f, 1.5f },
};
static const Template k_archer_extra[] = {
    { SHAPE_BOW, 12.0f, 29.0f, 1.0f, 1.1f, 1.4f },
    { SHAPE_QUIVER, -4.5f, 24.0f, 1.2f, 1.0f, -0.6f },
};

static float unit(uint32_t seed, int piece, uint32_t salt)
{
    return (float)(hash2(piece, (int)(seed & 0xffffu), salt ^ (seed >> 16)) & 0xffffu) / 65535.0f;
}

/* Where one piece is `time` seconds after it was thrown: a bouncing, tumbling fall under the world's gravity, simulated tick by tick. */
static void fly(const Template *t, int index, uint32_t seed, float time, float *x, float *y, float *angle)
{
    const float ceiling_speed = sqrtf(2.0f * GRAVITY * maxf(CEILING_UP - t->up, 4.0f));
    float vy = minf((80.0f + 120.0f * unit(seed, index, 1u)) * t->lift, ceiling_speed);
    float vx = t->reach * (28.0f + 62.0f * unit(seed, index, 2u));
    float spin = (unit(seed, index, 3u) - 0.5f) * 2.0f * (9.0f + 12.0f * unit(seed, index, 4u));
    float px = t->x;
    float py = t->up;
    float a = unit(seed, index, 5u) * 0.8f;
    const int ticks = (int)(time * (float)TICKS_PER_SECOND);
    for (int tick = 0; tick < ticks; tick++) {
        const float next_x = clampf(px + vx * TICK_DT, maxf(t->x - SPREAD_PX, -REACH_PX), minf(t->x + SPREAD_PX, REACH_PX));
        vx = next_x == px + vx * TICK_DT ? vx : 0.0f;                                  /* a piece that reaches the edge of where it may lie stops there: it does not slide on against it */
        px = next_x;
        py += vy * TICK_DT;
        vy -= GRAVITY * TICK_DT;
        a += spin * TICK_DT;
        if (py <= t->rest * PIECE_SCALE) {
            py = t->rest * PIECE_SCALE;
            if (vy < -35.0f) {
                vy = -vy * BOUNCE;
            } else {
                vy = 0.0f;
            }
            vx *= FRICTION;
            spin = t->shape == SHAPE_SKULL ? -vx / (3.3f * PIECE_SCALE) : spin * 0.55f;                      /* the skull rolls where it goes; the rest stop turning */
            if (fabsf(vy) < 60.0f && fabsf(vx) < 14.0f) {                                          /* (a piece that hops in place on its last bounces settles too) */
                const float face = t->shape == SHAPE_SWORD ? PI_F : PI_F * 0.5f;               /* a sword is drawn along x: a quarter turn would stand it on its point */
                const float flat = roundf(a / face) * face;                                    /* settles on a face: a quarter turn (a half for the sword) */
                a += (flat - a) * 0.3f;
                vx *= 0.8f;
            }
        }
    }
    *x = px;
    *y = py;
    *angle = a;
}

/* The way back: the lying piece rises on an arc to its place on the figure, turning upright. */
static void leap_home(const Template *t, float u, float *x, float *y, float *angle)
{
    const float e = u * u * (3.0f - 2.0f * u);
    float a = fmodf(*angle, 2.0f * PI_F);
    a = a > PI_F ? a - 2.0f * PI_F : (a < -PI_F ? a + 2.0f * PI_F : a);
    *x += (t->x - *x) * e;
    *y += (t->up - *y) * e + sinf(u * PI_F) * 9.0f;
    *angle = a * (1.0f - e);
}

void skeleton_break_begin(SkeletonBreak *broken, BreakKind kind, float fall, uint32_t seed)
{
    *broken = (SkeletonBreak){ 0 };
    if (fall <= 0.0f) {
        return;
    }
    broken->active = true;
    const float revive = SKELETON_REVIVE_TIME;
    const float back = revive - SKELETON_REASSEMBLE_TIME;
    const bool hit_flash = fall < BREAK_FLASH_TIME;
    const bool snap = fall >= revive - RETURN_SNAP;
    broken->figure = hit_flash || snap;
    broken->flash = broken->figure;
    if (broken->figure) {
        return;
    }
    const Template *extra = kind == BREAK_WANDERER ? k_wanderer_extra : (kind == BREAK_SWORDSMAN ? k_swordsman_extra : k_archer_extra);
    const int extras = kind == BREAK_ARCHER || kind == BREAK_SWORDSMAN ? 2 : 1;
    const int common = (int)(sizeof k_common / sizeof k_common[0]);
    broken->count = common + extras;
    for (int i = 0; i < broken->count; i++) {
        const Template *t = i < common ? &k_common[i] : &extra[i - common];
        fly(t, i, seed, minf(fall, back), &broken->x[i], &broken->y[i], &broken->angle[i]);
        broken->shape[i] = (uint8_t)t->shape;
        if (fall >= back - LYING_RATTLE && fall < back) {
            const int frame = (int)(fall * 30.0f);                                          /* a rattle: they shake where they lie */
            broken->x[i] += (float)((int)(hash2(i, frame, 0x7a77u) % 3u) - 1);
            broken->y[i] += (float)((int)(hash2(i, frame, 0x7a78u) % 2u));
        }
        if (fall >= back) {
            leap_home(t, clampf((fall - back) / (revive - RETURN_SNAP - back), 0.0f, 1.0f), &broken->x[i], &broken->y[i], &broken->angle[i]);
        }
    }
}

/* ---- The shapes, each in its own frame (x along it, y across it), centred on its middle ---- */

static bool in_ellipse(float x, float y, float cx, float cy, float rx, float ry)
{
    return part_in_ellipse(x, y, cx, cy, rx, ry);
}

/* A long bone: a shaft with a knob at each end. */
static bool long_bone(float x, float y, float half, float width, float knob)
{
    return part_near_stroke(x, y, -half, 0.0f, half, 0.0f, width) || in_ellipse(x, y, -half, 0.0f, knob, knob) || in_ellipse(x, y, half, 0.0f, knob, knob);
}

/* The colour of piece `shape` at its own (x, y), `light` being how much that spot faces the upper right (world space: pieces turn, the light does not). SHAPE_NO_COLOUR outside it. */
static int piece_colour(Shape shape, float x, float y, float light)
{
    const int bone = light > 0.35f ? BONE_LIT : (light > -0.35f ? BONE : BONE_SHADE);
    switch (shape) {
    case SHAPE_SKULL:
        if (!in_ellipse(x, y, 0.0f, 0.3f, 3.5f, 3.2f)) {
            return SHAPE_NO_COLOUR;
        }
        if (in_ellipse(x, y, 1.25f, 0.5f, 1.0f, 1.0f) || in_ellipse(x, y, -1.25f, 0.5f, 1.0f, 1.0f)) {
            return SOCKET;
        }
        if (y < -1.9f) {
            return fmodf(floorf(x * 1.5f) + 20.0f, 2.0f) < 1.0f ? (int)BONE_DARK : bone;     /* the teeth */
        }
        return x > -0.3f && x < 0.4f && y > 2.0f ? (int)BONE_DEEP : (in_ellipse(x, y, 0.0f, -0.9f, 0.5f, 0.7f) ? (int)SOCKET : bone);   /* a crack, a nose */
    case SHAPE_JAW:
        if (x > -2.3f && x < 2.3f && y > -1.3f && y < 0.3f && !(x > -1.4f && x < 1.4f && y > -0.9f)) {
            return y > -0.1f ? (int)BONE_LIT : bone;
        }
        return SHAPE_NO_COLOUR;
    case SHAPE_RIBS:
        if (x > -3.2f && x < 3.2f && y > -3.0f && y < 3.0f) {
            return x > -0.6f && x < 0.6f ? (int)BONE_LIT : (fmodf(floorf(y + 3.0f), 2.0f) < 1.0f ? bone : (int)BONE_GAP);
        }
        return SHAPE_NO_COLOUR;
    case SHAPE_SPINE:
        if (in_ellipse(x, y, -2.6f, 0.0f, 1.0f, 1.2f) || in_ellipse(x, y, 0.0f, 0.0f, 1.0f, 1.2f) || in_ellipse(x, y, 2.6f, 0.0f, 1.0f, 1.2f) || (fabsf(y) < 0.5f && fabsf(x) < 3.4f)) {
            return bone;
        }
        return SHAPE_NO_COLOUR;
    case SHAPE_PELVIS:
        if (in_ellipse(x, y, 0.0f, 0.0f, 3.5f, 2.2f)) {
            return in_ellipse(x, y, 0.0f, -0.3f, 1.3f, 1.0f) ? (int)BONE_GAP : bone;
        }
        return SHAPE_NO_COLOUR;
    case SHAPE_FEMUR:
        return long_bone(x, y, 3.8f, 0.7f, 1.25f) ? bone : SHAPE_NO_COLOUR;
    case SHAPE_SHIN:
        return long_bone(x, y, 3.3f, 0.6f, 1.0f) ? bone : SHAPE_NO_COLOUR;
    case SHAPE_ARM:
        return long_bone(x, y, 3.0f, 0.55f, 0.95f) ? bone : SHAPE_NO_COLOUR;
    case SHAPE_FOREARM:
        if (in_ellipse(x, y, 3.5f, 0.0f, 1.3f, 1.2f)) {
            return BONE_SHADE;
        }
        return long_bone(x, y, 3.0f, 0.55f, 0.9f) ? bone : SHAPE_NO_COLOUR;
    case SHAPE_HELMET:
        if (in_ellipse(x, y, 0.0f, 0.0f, 4.2f, 3.6f) && y > -1.0f) {
            return y > 2.0f ? (int)STEEL_LIT : (light > 0.0f ? (int)STEEL : (int)STEEL_DARK);
        }
        if (x > -4.9f && x < 4.9f && y > -1.5f && y < -0.9f) {
            return STEEL_DARK;                                                              /* the brim */
        }
        return SHAPE_NO_COLOUR;
    case SHAPE_SWORD:
        if (x > -6.0f && x < 9.0f && fabsf(y) < 0.85f - (x > 6.0f ? (x - 6.0f) * 0.2f : 0.0f)) {
            return y > 0.0f ? (int)STEEL_LIT : (int)STEEL;
        }
        if (x > -6.8f && x <= -6.0f && fabsf(y) < 2.3f) {
            return BRASS;                                                                   /* the guard */
        }
        if (x > -10.5f && x <= -6.8f && fabsf(y) < 0.7f) {
            return x < -10.0f ? (int)BRASS : (int)WOOD;                                     /* the grip and the pommel */
        }
        return SHAPE_NO_COLOUR;
    case SHAPE_BOW:
        if (y > -6.0f && y < 6.0f) {
            const float belly = 2.4f - y * y * 0.07f;
            if (fabsf(x - belly) < 0.65f) {
                return x > belly ? (int)WOOD_LIT : (int)WOOD;
            }
            if (fabsf(x + 1.4f) < 0.3f && y > -5.4f && y < 5.4f) {
                return BONE_SHADE;                                                          /* the string, slack */
            }
        }
        return SHAPE_NO_COLOUR;
    case SHAPE_QUIVER:
        if (x > -1.3f && x < 1.3f && y > -3.6f && y < 3.4f) {
            return y > 2.4f ? (int)FEATHER : (x > 0.0f ? (int)WOOD_LIT : (int)WOOD);
        }
        return SHAPE_NO_COLOUR;
    case SHAPE_CHAIN:
        if ((in_ellipse(x, y, -1.4f, 0.0f, 1.5f, 1.2f) && !in_ellipse(x, y, -1.4f, 0.0f, 0.6f, 0.5f)) || (in_ellipse(x, y, 1.6f, 0.0f, 1.5f, 1.2f) && !in_ellipse(x, y, 1.6f, 0.0f, 0.6f, 0.5f))) {
            return light > 0.0f ? (int)BRASS : (int)RUST;
        }
        return SHAPE_NO_COLOUR;
    case SHAPE_COUNT:
        break;
    }
    return SHAPE_NO_COLOUR;
}

bool skeleton_break_pixel(const SkeletonBreak *broken, float x, float up, int *colour, int *depth, int *group)
{
    *colour = SHAPE_NO_COLOUR;
    if (!broken->active || broken->figure) {
        return false;
    }
    for (int i = 0; i < broken->count; i++) {
        const float dx = x - broken->x[i];
        const float dy = up - broken->y[i];
        if (dx * dx + dy * dy > 200.0f) {
            continue;
        }
        const float c = cosf(broken->angle[i]);
        const float s = sinf(broken->angle[i]);
        const int piece = piece_colour((Shape)broken->shape[i], (dx * c + dy * s) / PIECE_SCALE, (-dx * s + dy * c) / PIECE_SCALE, clampf(dx * 0.2f + dy * 0.45f, -1.0f, 1.0f));
        if (piece != SHAPE_NO_COLOUR) {
            *colour = piece;
            *depth = i;
            *group = 80 + i;
            return true;
        }
    }
    return true;                                                                            /* the figure is gone from here */
}

int skeleton_break_tint(const SkeletonBreak *broken, int colour)
{
    return broken->flash && colour != SHAPE_NO_COLOUR ? BREAK_FLASH_WHITE : colour;
}
