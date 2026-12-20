/*
 * draw_calves.[ch] - Reindeer Stables' trapped calves (see draw_calves.h).
 */
#include "render/draw_calves.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/rng.h"
#include "render/calf_art.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/part_shapes.h"
#include "render/shape_art.h"
#include "render/shape_canvas.h"
#include "render/shape_tone.h"

#define OUTLINE   0x2a160e
#define NOSE      0x3a2018
#define PLANK     0x7a5530
#define PLANK_DK  0x4a3018
#define PLANK_LT  0xa8743e
#define BRASS     0xe8c25a
#define MID_UP    20            /* the box's middle is this far above the feet */
#define REACH     36
#define X0        (-21)         /* the art's first column is this far behind the stall's middle (the calf is centred in its stall) */

#define GATE_BACK_DEPTH 6       /* the depth of what lies behind the calf (the back wall); the splinters of a freed gate are on the floor, drawn with the calf's layer order too */
#define GATE_HALF   25.0f       /* the stall: this far either side of its middle... */
#define GATE_TOP    41.5f       /* ...and this tall (the calf is 36 tall and 40 long: it stands INSIDE) */
#define GATE_POST   22.4f       /* the posts are outside this */
#define WALL        0x3a2414
#define WALL_DK     0x24160c
#define WALL_LT     0x5a3a20
#define STRAW       0xd8b050
#define STRAW_DK    0x9a7a30

/* The stall: a dark back wall of planks behind the calf, straw on the floor round its hooves, and in front of it two posts, a top beam, a foot rail, a middle rail, timber uprights every 6 px and a brass padlock, so the calf stands inside a cage. `crack` 0..1: uprights are missing and the rest are shaken loose. */
static int gate_colour(float crack, int variant, float a, float up, int *depth, int *group)
{
    *depth = 0;
    *group = 1;                                                                          /* one group with the calf: no ink between the stall and what is in it (the ink ate the gaps between the uprights) */
    if (a < -GATE_HALF || a > GATE_HALF || up < 0.0f || up > GATE_TOP) {
        return SHAPE_NO_COLOUR;
    }
    const bool post = fabsf(a) > GATE_POST;
    const bool beam = up > GATE_TOP - 3.6f;
    const bool rail = up > 3.0f && up < 6.4f;                                            /* a foot rail only: a middle rail would cut the calf in two */
    const int upright = (int)floorf((a + GATE_HALF) / 6.0f);
    if (crack > 0.0f && !post && !beam) {                                                /* the uprights that have flown out */
        const uint32_t h = hash2(upright, (int)floorf(up / 9.0f), 0xc41fu + (uint32_t)variant);
        if ((float)(h % 100u) / 100.0f < crack * 1.1f) {
            return SHAPE_NO_COLOUR;
        }
    }
    if (part_in_rect(a, up, 20.0f, 13.0f, 24.6f, 17.4f)) {                                /* the padlock, on the latch of the right post */
        return (int)(part_in_rect(a, up, 21.6f, 14.2f, 23.2f, 15.6f) ? NOSE : BRASS);
    }
    if (post || beam || rail) {
        const bool lit = a > GATE_POST + 1.6f || (beam && up > GATE_TOP - 1.4f) || (rail && a > 0.0f && up > 5.4f);
        return (int)(lit ? PLANK_LT : ((int)floorf(up * 0.5f) % 5 == 4 ? PLANK_DK : PLANK));
    }
    const float bar = fmodf(a + GATE_HALF, 6.0f);                                        /* uprights, 1.6 wide with 4.4 between: the calf shows through, behind them */
    if (bar < 1.6f) {
        return (int)(bar > 1.0f ? PLANK_LT : (hash2((int)floorf(a), (int)floorf(up), 0x91u) % 6u == 0 ? PLANK_DK : PLANK));
    }
                                                                                         /* what lies behind the calf: the back wall and the straw (the same group) */
    if (up < 8.0f) {
        *depth = 2;                                                                      /* straw over its hooves */
        const uint32_t h = hash2((int)floorf(a), (int)floorf(up), 0x57a3u + (uint32_t)variant);
        if (up < 6.0f - (float)(h % 3u)) {
            return (int)(h % 4u == 0 ? STRAW_DK : STRAW);
        }
    }
    *depth = 6;
    const float plank = fmodf(a + GATE_HALF, 7.0f);
    return (int)(plank < 1.0f ? WALL_DK : (plank > 5.8f ? WALL_LT : WALL));
}

/* What is left of the gate once the calf is free: broken planks lying about the floor. */
static int splinter_colour(float a, float up, int *depth, int *group)
{
    *depth = 6;
    *group = 7;
    if (up > 3.6f || a < -19.0f || a > 19.0f) {
        return SHAPE_NO_COLOUR;
    }
    for (int k = 0; k < 4; k++) {
        const float x = -17.0f + (float)k * 9.0f;
        if (part_near_stroke(a, up, x, 0.6f + (float)(k & 1), x + 4.8f, 1.6f + (float)((k + 1) & 1) * 1.6f, 0.7f)) {
            return (int)(k & 1 ? PLANK_LT : PLANK);
        }
    }
    return SHAPE_NO_COLOUR;
}

static const WreckKey *keys_of(int variant)
{
    switch (variant % 3) {
    case 1:
        return k_calf_keys_1;
    case 2:
        return k_calf_keys_2;
    default:
        return k_calf_keys_0;
    }
}

void draw_calf_at(SDL_Renderer *renderer, const Villager *calf, int sx, int sy, float time)
{
    const VillagerPose pose = villager_pose(calf);
    const bool free = pose.state == VILLAGER_FREE;
    const float shake = pose.state == VILLAGER_CRACKING ? sinf(time * 70.0f) * 1.1f : 0.0f;
    const ShapeArt *art = &art_calf_stand_a;                                            /* the same calf before and after it is freed: no scarf, no new design (the user, 2026-12-20) */
    if (((int)floorf(time * 1.6f + (float)calf->variant)) % 2 != 0) {
        art = &art_calf_stand_b;                                                        /* it breathes: head and neck down a pixel */
    }
    shape_begin(REACH);
    /* Painted back to front (the canvas keeps the last pixel set): the stall's back wall, then the calf, then the cage in front of it (posts, beams, uprights, straw), so the calf stands INSIDE. */
    for (int layer = 0; layer < 3; layer++) {
        if (layer == 1) {
            const int lift = free ? (int)lroundf(pose.hop) : 0;
            shape_art_stamp(art, keys_of(pose.variant), MID_UP, 1, X0, art->height + lift, 0.0f, 3, 1);        /* the calf: ONE group, so no ink between its head, neck and body */
            continue;
        }
        for (int iy = -REACH; iy <= REACH; iy++) {
            for (int ix = -REACH; ix <= REACH; ix++) {
                const float a = (float)ix + 0.5f;
                const float up = (float)(MID_UP - iy) - 0.5f;
                int depth;
                int group;
                const int colour = free ? splinter_colour(a, up, &depth, &group) : gate_colour(pose.crack, pose.variant, a - shake, up, &depth, &group);
                const bool behind = depth == GATE_BACK_DEPTH;
                if (colour != SHAPE_NO_COLOUR && behind == (layer == 0)) {
                    shape_set(ix, iy, colour, depth, group);
                }
            }
        }
    }
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 60);
}

void draw_calves(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *calf = &game->villagers.items[i];
        const int sx = origin_x + to_pixel(calf->feet.x);
        if (calf->active && sx > -CALF_REACH_X - 2 && sx < view_w + CALF_REACH_X + 2) {
            draw_calf_at(renderer, calf, sx, to_pixel(calf->feet.y), time);
        }
    }
}
