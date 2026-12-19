/*
 * draw_constructs.[ch] - The village's springs and spikes (see draw_constructs.h).
 */
#include "render/draw_constructs.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"

#define OUTLINE      0x3a1d0d
#define COIL_RED     0xd8323c
#define COIL_CREAM   0xfff0dc
#define COIL_SHADE   0xa8202e
#define CAP_GREEN    0x46c07a
#define CAP_GREEN_HI 0x9af0b8
#define CAP_GREEN_LO 0x2a8a56
#define CAP_RED      0xe8404c
#define CAP_RED_HI   0xff9a9a
#define CAP_RED_LO   0xa8202e
#define SUGAR        0xffffff

static const uint32_t k_crystal[5][3] = {          /* shade, body, light */
    { 0xb04c86, 0xee7fb8, 0xffc4e2 },
    { 0x3f6fb0, 0x7fb8f0, 0xcfe8ff },
    { 0x2f9a78, 0x6fe0b0, 0xc8ffe4 },
    { 0x8d94b2, 0xe3dcc6, 0xfffaea },                 /* Blizzard Pass's bone spikes: cold shadow, bone, a warm light */
    { 0x3a2c28, 0x8a5a38, 0xc89060 },                 /* Abandoned Mine's rusted spikes: iron gone brown, a pick head's dull glint */
};

#define BONE_SPIKES 3
#define RUST_SPIKES 4

/* The spring: x from its middle, up from its feet; 0 = nothing. */
static uint32_t spring_at(int x, int up, int rise, bool tall)
{
    const int top = rise;                               /* the cap's underside */
    const uint32_t hi = tall ? CAP_RED_HI : CAP_GREEN_HI;
    const uint32_t mid = tall ? CAP_RED : CAP_GREEN;
    const uint32_t lo = tall ? CAP_RED_LO : CAP_GREEN_LO;
    /* The cap: a rounded gumdrop, three pixels thick, sugared. */
    if (up >= top && up <= top + 4) {
        const int half = up == top + 4 ? 4 : (up == top ? 5 : 6);
        if (x >= -half && x <= half) {
            if (up == top + 4 || (up == top + 3 && x >= 1 && x <= 3)) {
                return hi;
            }
            if ((x + up) % 4 == 0 && up == top + 2) {
                return SUGAR;
            }
            return x >= 3 ? lo : mid;
        }
        return 0;
    }
    /* The coil: stripes slanting up and across between the cap and the base. */
    if (up >= 2 && up < top && x >= -4 && x <= 4) {
        return ((up + x + 20) / 2) % 2 == 0 ? (x >= 2 ? COIL_SHADE : COIL_RED) : COIL_CREAM;
    }
    /* The base plate. */
    if (up >= 0 && up <= 1 && x >= -6 && x <= 6) {
        return up == 1 ? COIL_CREAM : COIL_SHADE;
    }
    return 0;
}

void draw_spring_at(SDL_Renderer *renderer, const Spring *spring, int sx, int sy)
{
    const int rise = 8 - (int)floorf(5.0f * spring_squash(spring) + 0.5f);       /* the coil's height: squashed to 3, at rest 8 */
    for (int dy = -SPRING_REACH_UP; dy <= 0; dy++) {
        for (int dx = -SPRING_REACH_X; dx <= SPRING_REACH_X; dx++) {
            const int up = -dy;
            uint32_t colour = spring_at(dx, up, rise, spring->tall);
            if (colour == 0 && (spring_at(dx - 1, up, rise, spring->tall) || spring_at(dx + 1, up, rise, spring->tall) ||
                                spring_at(dx, up - 1, rise, spring->tall) || spring_at(dx, up + 1, rise, spring->tall))) {
                colour = OUTLINE;
            }
            if (colour != 0) {
                fill_square(renderer, colour, sx + dx, sy + dy, 1);
            }
        }
    }
}

/* One crystal of the cluster: its tip at (tip_x, tip_up), a wedge widening to `half` pixels either side at the foot. */
static uint32_t crystal_at(int x, int up, int centre, int height, int half, const uint32_t *ramp)
{
    if (up < 0 || up >= height) {
        return 0;
    }
    const int width = (half * (height - up) + height - 1) / height;     /* narrower with height: a point at the top */
    const int across = x - centre;
    if (across < -width || across > width - 1) {
        return 0;
    }
    if (across >= width - 2 && width > 1) {
        return ramp[0];                                   /* the shaded right-hand face... */
    }
    if (across <= -width + 1 && up > 1) {
        return ramp[2];                                   /* ...and the lit left edge (light from the upper right lands on the points) */
    }
    return up >= height - 2 ? ramp[2] : ramp[1];
}

static uint32_t spike_at(int x, int up, int tiles, int variant)
{
    const uint32_t *ramp = k_crystal[variant];
    /* Three crystals a tile, different heights: the middle one tallest. */
    static const int k_height[6] = { 7, 10, 8, 9, 6, 10 };
    static const int k_offset[6] = { 3, 8, 13, 19, 25, 29 };
    for (int i = 0; i < tiles * 3; i++) {
        const uint32_t colour = crystal_at(x, up, k_offset[i], k_height[i], i % 2 == 0 ? 4 : 3, ramp);
        if (colour != 0) {
            return colour;
        }
    }
    return 0;
}

void draw_spike_at(SDL_Renderer *renderer, const Spike *spike, int sx, int sy)
{
    const int wide = spike->tiles * TILE_SIZE;
    for (int dy = -SPIKE_REACH_UP; dy <= 0; dy++) {
        for (int dx = -2; dx <= wide + 1; dx++) {
            const int up = -dy;
            uint32_t colour = spike_at(dx, up, spike->tiles, spike->variant);
            if (colour == 0 && (spike_at(dx - 1, up, spike->tiles, spike->variant) || spike_at(dx + 1, up, spike->tiles, spike->variant) ||
                                spike_at(dx, up - 1, spike->tiles, spike->variant) || spike_at(dx, up + 1, spike->tiles, spike->variant))) {
                colour = OUTLINE;
            }
            if (colour != 0) {
                fill_square(renderer, colour, sx + dx, sy + dy, 1);
            }
        }
    }
}

void draw_constructs(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w)
{
    (void)sheet;
    for (int i = 0; i < MAX_SPIKES; i++) {
        const Spike *spike = &game->spikes.items[i];
        const int sx = origin_x + to_pixel(spike->feet.x);
        if (spike->active && sx > -2 * TILE_SIZE - 4 && sx < view_w + 4) {
            Spike shown = *spike;
            if (game->mine.present) {
                shown.variant = RUST_SPIKES;                 /* the mine's are rusted iron: spike beds and broken pick heads */
            } else if (game->pass.present) {
                shown.variant = BONE_SPIKES;                 /* the pass's spikes are bone: the same shapes, the colour of what the Baron left there */
            }
            draw_spike_at(renderer, &shown, sx, to_pixel(spike->feet.y));
        }
    }
    for (int i = 0; i < MAX_SPRINGS; i++) {
        const Spring *spring = &game->springs.items[i];
        const int sx = origin_x + to_pixel(spring->feet.x);
        if (spring->active && sx > -SPRING_REACH_X - 2 && sx < view_w + SPRING_REACH_X + 2) {
            draw_spring_at(renderer, spring, sx, to_pixel(spring->feet.y));
        }
    }
}
