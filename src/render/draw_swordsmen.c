/*
 * draw_swordsmen.[ch] - Blizzard Pass's Bone Swordsmen (see draw_swordsmen.h).
 */
#include "render/draw_swordsmen.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_frozen.h"
#include "render/draw_util.h"
#include "render/draw_wanderers.h"
#include "render/frost.h"
#include "render/paint.h"
#include "render/part_shapes.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"
#include "render/skeleton_break.h"
#include "render/skeleton_parts.h"

#define OUTLINE   0x080a1c
#define AMBER     0xffb347
#define AMBER_HOT 0xffe9a8
#define MID_UP    SKELETON_MID_UP
#define CLOAK     0x27387e
#define CLOAK_DARK 0x182260
#define CLOAK_LIT 0x5873c4
#define CLOAK_TEAL 0x2f9aa6
#define IRON      0x56608a
#define IRON_DARK 0x2c3358
#define IRON_LIT  0xa6b2d6
#define RUST      0x9c5e36
#define RUST_LIT  0xdc9c64
#define LEATHER   0x4a3426
#define BLADE_LEN 18.0f

static float mixf(float a, float b, float t)
{
    return a + (b - a) * t;
}

typedef struct Look {
    Skeleton bones;
    SkeletonBreak broken;   /* the pieces of one that was struck */
    float hand_x;
    float hand_up;
    float tip_x;
    float tip_up;
    float cloak;            /* the offset ahead of the feet that the hem streams to */
    float thrust;
    float pulse;            /* the telegraph's glow: the blade and the sockets */
} Look;

/* The rusted sword: a notched blade with a fuller, a crossguard, a wrapped grip, a pommel. */
static int sword_at(const Look *look, float x, float up)
{
    const float vx = look->tip_x - look->hand_x;
    const float vy = look->tip_up - look->hand_up;
    const float along = ((x - look->hand_x) * vx + (up - look->hand_up) * vy) / (BLADE_LEN * BLADE_LEN);
    const float px = x - look->hand_x;
    const float py = up - look->hand_up;
    const float side = (px * -vy + py * vx) / BLADE_LEN;                           /* across the blade: + is its lit edge (upper right) */
    if (along > 0.12f && along < 1.0f) {
        const float half = 1.45f * (1.0f - 0.55f * along * along);                  /* tapering to the point */
        if (fabsf(side) < half) {
            const uint32_t h = hash2((int)floorf(x * 2.0f), (int)floorf(up * 2.0f), 0x5a3d);
            if (along > 0.35f && side < -half * 0.5f && h % 8u == 0u) {
                return SHAPE_NO_COLOUR;                                              /* a notch in the edge */
            }
            int colour = fabsf(side) < 0.28f ? (int)IRON_LIT : (side > 0.0f ? (int)IRON_LIT : (int)IRON);
            if (h % 9u == 0u || (along < 0.4f && h % 4u == 0u)) {
                colour = side > 0.0f ? (int)RUST_LIT : (int)RUST;                    /* rust, thicker toward the hilt */
            }
            return (int)rgb_mix((uint32_t)colour, AMBER_HOT, (int)(look->pulse * 140.0f * along));
        }
    }
    if (part_near_stroke(x, up, look->hand_x - (-vy) / BLADE_LEN * 3.0f, look->hand_up - vx / BLADE_LEN * 3.0f,
                         look->hand_x + (-vy) / BLADE_LEN * 3.0f, look->hand_up + vx / BLADE_LEN * 3.0f, 0.85f)) {
        return IRON_LIT;                                                             /* the crossguard */
    }
    if (part_near_stroke(x, up, look->hand_x, look->hand_up, look->hand_x - vx / BLADE_LEN * 2.4f, look->hand_up - vy / BLADE_LEN * 2.4f, 0.8f)) {
        return LEATHER;                                                              /* the grip */
    }
    if (part_in_ellipse(x, up, look->hand_x - vx / BLADE_LEN * 3.4f, look->hand_up - vy / BLADE_LEN * 3.4f, 1.1f, 1.1f)) {
        return RUST_LIT;                                                             /* the pommel */
    }
    return SHAPE_NO_COLOUR;
}

/* The iron cap: a dented dome with a dark rolled brim, a nose guard, rivets, one horn and the stump of the other. */
static int helmet_at(const Look *look, float x, float up)
{
    float sx;
    float sy;
    skeleton_skull(&look->bones, &sx, &sy);
    sx = floorf(sx + 0.5f);
    const float dx = x - sx;
    const float dy = up - sy;
    if (part_in_ellipse(x, up, sx - 0.6f, sy + 3.6f, 6.2f, 5.0f) && dy > 1.4f) {
        if (dy < 2.4f) {
            return 0x232a4c;                                                         /* the rolled brim, dark */
        }
        if (dy > 3.0f && dy < 4.0f && ((int)floorf(dx + 12.0f) % 3 == 0)) {
            return IRON_LIT;                                                         /* a row of rivets */
        }
        if (part_in_ellipse(x, up, sx - 2.2f, sy + 4.0f, 1.2f, 0.8f)) {
            return IRON_DARK;                                                        /* a dent */
        }
        if (dx < -3.0f && ((int)floorf(up) + (int)floorf(x)) % 3 == 0) {
            return RUST;                                                             /* rust running down the back */
        }
        const float u = (sy + 2.6f - up) / 4.4f * 0.8f + dx / 6.6f * 0.6f;
        return u > 0.5f ? (int)IRON_LIT : (u > -0.1f ? (int)IRON : (int)IRON_DARK);
    }
    if (part_in_rect(x, up, sx + 5.0f, sy - 1.6f, sx + 6.0f, sy + 1.4f)) {
        return up < sy - 0.6f ? (int)IRON_LIT : (int)IRON;                           /* the nose guard: a thin bar down the front of the face */
    }
    if (part_near_stroke(x, up, sx - 2.4f, sy + 5.2f, sx - 4.8f, sy + 8.4f, 0.85f) || part_near_stroke(x, up, sx - 4.8f, sy + 8.4f, sx - 4.0f, sy + 11.2f, 0.65f)) {
        return up > sy + 8.0f ? (int)BONE_LIT : (int)BONE;                          /* a curved horn of bone */
    }
    if (part_near_stroke(x, up, sx + 2.6f, sy + 5.6f, sx + 3.8f, sy + 7.4f, 0.8f)) {
        return BONE_SHADE;                                                           /* the other, snapped off at the stump */
    }
    return SHAPE_NO_COLOUR;
}

/* The shoulder plate on its near shoulder, the back one, with two spikes. */
static int pauldron_at(const Look *look, float x, float up)
{
    const float bx = x - skeleton_sway(&look->bones, up);
    if (part_in_ellipse(bx, up, -6.0f, 24.4f, 3.2f, 2.4f) && up > 22.8f) {
        if (up > 25.6f) {
            return IRON_LIT;
        }
        return bx < -7.4f ? (int)IRON_DARK : (int)IRON;
    }
    if (part_near_stroke(bx, up, -8.0f, 25.6f, -9.8f, 28.0f, 0.6f) || part_near_stroke(bx, up, -5.8f, 26.4f, -7.0f, 28.8f, 0.6f)) {
        return IRON_LIT;                                                             /* the spikes, back and up */
    }
    return SHAPE_NO_COLOUR;
}

/* The leather strap across the ribs, and a fleck of rust at the hip. */
static int armour_at(const Look *look, float x, float up)
{
    const float bx = x - skeleton_sway(&look->bones, up);
    if (part_near_stroke(bx, up, -3.6f, 25.2f, 3.2f, 18.4f, 0.65f)) {
        return up > 22.0f ? (int)LEATHER : (int)IRON_DARK;                          /* the strap, with a buckle low on the hip */
    }
    if (part_in_rect(bx, up, 2.0f, 17.6f, 3.8f, 19.0f)) {
        return RUST_LIT;
    }
    return SHAPE_NO_COLOUR;
}

static int colour_at(const Look *look, float x, float up, int *depth, int *group)
{
    int piece;
    if (skeleton_break_pixel(&look->broken, x, up, &piece, depth, group)) {
        return piece;
    }
    *depth = 0;
    *group = 50;
    const int blade = sword_at(look, x, up);
    if (blade != SHAPE_NO_COLOUR) {
        return blade;
    }
    *depth = 1;
    *group = 51;
    int colour = helmet_at(look, x, up);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    colour = pauldron_at(look, x, up);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    colour = armour_at(look, x, up);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    colour = skeleton_bone_at(&look->bones, x, up, 2, depth, group);
    if (colour != SHAPE_NO_COLOUR) {
        return colour;
    }
    /* The cloak: from the shoulders to a ragged hem of long tongues, behind the bones, streaming where the wind sends it; a teal lining shows on the lit edge. */
    *depth = 9;
    *group = 52;
    if (up > 5.0f && up < 27.4f) {
        const float hang = (27.4f - up) / 22.4f;
        const float centre = skeleton_sway(&look->bones, up) - 4.6f - hang * 2.0f + look->cloak * hang * hang;
        const float half = 3.2f + hang * 3.6f;
        const int tongue = (int)floorf((x - centre + 8.0f) * 0.7f);
        const float hem = 3.0f + (float)((tongue * 7 + 2) % 5) * 1.6f;
        if (x > centre - half && x < centre + half && up > hem) {
            return x > centre + half - 1.2f ? (int)CLOAK_TEAL : (up > 19.0f ? (int)CLOAK_LIT : (x < centre - half + 1.4f ? (int)CLOAK_DARK : (int)CLOAK));
        }
    }
    return SHAPE_NO_COLOUR;
}

void draw_swordsman_at(SDL_Renderer *renderer, const Swordsman *swordsman, int sx, int sy)
{
    const SwordsmanPose pose = swordsman_pose(swordsman);
    Look look = { .thrust = pose.thrust, .pulse = pose.pulse };
    skeleton_break_begin(&look.broken, BREAK_SWORDSMAN, pose.fall, (uint32_t)swordsman->home_x);
    look.bones.lean = 1.4f + pose.lean * 1.1f + pose.thrust * 2.6f;
    look.bones.step = swordsman->state == SWORDSMAN_ADVANCING ? sinf(swordsman->walk_distance * 3.14159265f / WANDERER_STEP_PX) : 0.0f;
    look.bones.jaw = pose.raise > 0.3f ? 0.9f : 0.15f;
    look.bones.glow = AMBER;
    look.bones.glow_amount = 0.8f + 0.2f * pose.pulse;                              /* a banked ember in the sockets, flaring in the telegraph */
    /* The hand carries the sword: low and forward on the march, straight up over its head when raised, straight out in the thrust. */
    const float angle_deg = mixf(mixf(-40.0f, 84.0f, pose.raise), 4.0f, pose.thrust);
    const float angle = angle_deg * 3.14159265f / 180.0f;
    look.hand_x = mixf(mixf(8.5f, 6.0f, pose.raise), 9.5f + pose.thrust * 8.0f, pose.thrust);
    look.hand_up = mixf(mixf(18.5f, 30.0f, pose.raise), 23.0f, pose.thrust);
    look.tip_x = look.hand_x + BLADE_LEN * cosf(angle);
    look.tip_up = look.hand_up + BLADE_LEN * sinf(angle);
    look.bones.arm_a[0] = look.hand_x;
    look.bones.arm_a[1] = look.hand_up;
    look.bones.arm_b[0] = mixf(-3.0f, -1.0f, pose.raise);                               /* the free arm, at its back, clear of the ribs */
    look.bones.arm_b[1] = mixf(15.0f, 27.0f, pose.raise);
    look.cloak = pose.cloak * (float)pose.facing * 9.0f;                          /* (the wind's way in the world, as ahead of it) */
    const int dir = pose.facing;
    const SDL_Rect box = { sx - SKELETON_RADIUS, sy - MID_UP - SKELETON_RADIUS, 2 * SKELETON_RADIUS + 1, 2 * SKELETON_RADIUS + 1 };
    if (pose.frozen > 0.0f) {
        frost_begin(box.x, box.y, pose.frozen, swordsman->walk_distance);
    }
    shape_begin(SKELETON_RADIUS);
    for (int iy = -SKELETON_RADIUS; iy <= SKELETON_RADIUS; iy++) {
        for (int ix = -SKELETON_RADIUS; ix <= SKELETON_RADIUS; ix++) {
            const float a = ((float)ix + 0.5f) * (float)dir;
            const float u = (float)(MID_UP - iy) - 0.5f;
            int depth;
            int group;
            const int colour = skeleton_break_tint(&look.broken, colour_at(&look, a, u, &depth, &group));
            if (colour != SHAPE_NO_COLOUR) {
                shape_set(ix, iy, colour, depth, group);
                if (skeleton_joint_at(&look.bones, a, u, group)) {
                    shape_joint(ix, iy, group);
                }
            }
        }
    }
    shape_end(renderer, sx, sy - MID_UP, rgb_mix(OUTLINE, AMBER, (int)(pose.pulse * 255.0f)), 70);
    if (pose.frozen > 0.0f) {
        frost_end();
        draw_frozen(renderer, box, pose.frozen, (uint32_t)(swordsman->facing + 11), swordsman->walk_distance);
    }
}

void draw_swordsmen(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_SWORDSMEN; i++) {
        const Swordsman *swordsman = &game->pass.swordsmen.items[i];
        if (!swordsman->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(swordsman->body.pos.x + swordsman->body.size.x / 2.0f);
        if (sx < -SKELETON_RADIUS - 2 || sx > view_w + SKELETON_RADIUS + 2) {
            continue;
        }
        draw_swordsman_at(renderer, swordsman, sx, to_pixel(swordsman->body.pos.y + swordsman->body.size.y));
    }
}
