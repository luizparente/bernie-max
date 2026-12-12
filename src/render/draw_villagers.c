/*
 * draw_villagers.[ch] - The gingerbread folk of Gingerbread Village (see draw_villagers.h).
 */
#include "render/draw_villagers.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"

#define NONE 0u

#define COOKIE       0xb9762f
#define COOKIE_LIGHT 0xdc9d4c
#define COOKIE_SHADE 0x8a4f20
#define ICING_LINE   0xfff4e2
#define RAISIN       0x2a1420
#define OUTLINE      0x3a1d0d
#define BLOCK_FILL   0xe4f4ff
#define BLOCK_DITHER 0xcfe6f8
#define BLOCK_EDGE   0x7fb0d8
#define BLOCK_GLINT  0xffffff
#define BLOCK_CRACK  0x4a78a8
#define BLOCK_OUTLINE 0x35557a

static const uint32_t k_scarf[VILLAGER_VARIANTS] = { 0xe0303a, 0x3fae78, 0xe0a040, 0x6b5fd0 };

static bool in_ellipse(int x, int up, int cx, int cy, int rx, int ry)
{
    const float a = (float)(x - cx) / (float)rx;
    const float b = (float)(up - cy) / (float)ry;
    return a * a + b * b <= 1.0f;
}

/* The gingerbread person (picture pixel x right of its middle, up from its feet): NONE outside. */
static uint32_t figure_at(int x, int up, bool free, int variant)
{
    const bool arms_up = free;
    /* The scarf: a band at the neck and a tail on the shaded side. */
    if (up >= 11 && up <= 12 && x >= -4 && x <= 4) {
        return k_scarf[variant];
    }
    if (x >= 2 && x <= 4 && up >= 8 && up <= 10) {
        return k_scarf[variant];                                  /* the scarf's tail hangs down the front */
    }
    /* The head: round, with raisin eyes, a smile, icing cheeks. */
    if (in_ellipse(x, up, 0, 16, 5, 5)) {
        if (up == 17 && (x == -2 || x == 2)) {
            return RAISIN;
        }
        if (up == 14 && x >= -2 && x <= 2 && (free ? (x == -2 || x == 2 || x == 0) : (x == 0 || x == -1 || x == 1))) {
            return free ? ICING_LINE : RAISIN;                    /* a smile, or a worried mouth */
        }
        if (free && up == 15 && (x == -3 || x == 3)) {
            return 0xff9ab8;                                      /* cheeks */
        }
        return x >= 2 ? COOKIE_LIGHT : (x <= -3 ? COOKIE_SHADE : COOKIE);
    }
    /* The body, with two icing buttons. */
    if (up >= 4 && up <= 10 && x >= -4 && x <= 4) {
        if (x == 0 && (up == 6 || up == 8)) {
            return ICING_LINE;
        }
        return x >= 3 ? COOKIE_LIGHT : (x <= -3 ? COOKIE_SHADE : COOKIE);
    }
    /* The arms: down at his sides, or up in joy; icing cuffs. */
    if (!arms_up && up >= 5 && up <= 10 && ((x >= -7 && x <= -5) || (x >= 5 && x <= 7))) {
        return up == 5 ? ICING_LINE : COOKIE;
    }
    if (arms_up && up >= 11 && up <= 17 && ((x >= -8 && x <= -6 && up - 11 >= (-6 - x) - 1) || (x >= 6 && x <= 8 && up - 11 >= (x - 6) - 1))) {
        return up >= 16 ? ICING_LINE : (x > 0 ? COOKIE_LIGHT : COOKIE);
    }
    if (arms_up && up >= 8 && up <= 10 && ((x >= -6 && x <= -5) || (x >= 5 && x <= 6))) {
        return COOKIE;
    }
    /* The legs and their icing feet. */
    if (up >= 0 && up <= 3 && ((x >= -4 && x <= -1) || (x >= 1 && x <= 4))) {
        return up == 0 ? ICING_LINE : (x > 0 ? COOKIE_LIGHT : COOKIE_SHADE);
    }
    return NONE;
}

/* The block of icing: rounded corners, a bevel. 1 = edge, 2 = inside, 0 = outside. */
static int block_at(int x, int up)
{
    if (x < -8 || x > 7 || up < 0 || up > 23) {
        return 0;
    }
    const bool corner = (x == -8 || x == 7) && (up == 0 || up == 23);
    if (corner) {
        return 0;
    }
    return (x == -8 || x == 7 || up == 0 || up == 23) ? 1 : 2;
}

static bool is_crack(int x, int up, float crack)
{
    if (crack <= 0.0f || up > (int)(23.0f * crack) + 2) {
        return false;
    }
    const int zig = (up * 3) % 8;
    const int line_a = (zig < 4 ? zig : 8 - zig) - 4 + 2;
    const int line_b = 3 - (zig < 4 ? zig : 8 - zig);
    return x == line_a || (crack > 0.45f && x == line_b);
}

static uint32_t mix(uint32_t a, uint32_t b, float t)
{
    const float ar = (float)((a >> 16) & 0xff), ag = (float)((a >> 8) & 0xff), ab = (float)(a & 0xff);
    const float br = (float)((b >> 16) & 0xff), bg = (float)((b >> 8) & 0xff), bb = (float)(b & 0xff);
    return ((uint32_t)(ar + (br - ar) * t) << 16) | ((uint32_t)(ag + (bg - ag) * t) << 8) | (uint32_t)(ab + (bb - ab) * t);
}

void draw_villager_at(SDL_Renderer *renderer, const Villager *villager, int sx, int sy, float time)
{
    const VillagerPose pose = villager_pose(villager);
    const bool free = pose.state == VILLAGER_FREE;
    const int hop = (int)floorf(pose.hop + 0.5f);
    const int shake = pose.state == VILLAGER_CRACKING ? ((int)floorf(time * 50.0f) % 3) - 1 : 0;
    for (int dy = -VILLAGER_REACH_UP; dy <= 0; dy++) {
        for (int dx = -VILLAGER_REACH_X; dx <= VILLAGER_REACH_X; dx++) {
            const int up = -dy - hop * (free ? 1 : 0);
            uint32_t colour = NONE;
            if (free) {
                colour = figure_at(dx, up, true, pose.variant);
                if (colour == NONE) {
                    const bool edge = figure_at(dx - 1, up, true, pose.variant) != NONE || figure_at(dx + 1, up, true, pose.variant) != NONE ||
                                      figure_at(dx, up - 1, true, pose.variant) != NONE || figure_at(dx, up + 1, true, pose.variant) != NONE;
                    colour = edge ? OUTLINE : NONE;
                }
            } else {
                const int in_block = block_at(dx + shake, up);
                const uint32_t figure = figure_at(dx + shake, up, false, pose.variant);
                if (in_block == 1) {
                    colour = BLOCK_OUTLINE;
                } else if (in_block == 2) {
                    colour = figure != NONE ? mix(figure, 0xcfe8ff, 0.45f) : (((dx + up) & 1) ? BLOCK_FILL : BLOCK_DITHER);
                    if (dx + shake == 6 || up == 22) {
                        colour = BLOCK_EDGE;                                         /* the bevel, lit at the upper right */
                    }
                    if (is_crack(dx + shake, up, pose.crack)) {
                        colour = BLOCK_CRACK;
                    }
                    if ((dx + shake == 5 && up >= 17 && up <= 20) || (dx + shake == 4 && up == 21)) {
                        colour = BLOCK_GLINT;                                        /* a glint */
                    }
                }
            }
            if (colour != NONE) {
                fill_square(renderer, colour, sx + dx, sy + dy, 1);
            }
        }
    }
}

void draw_villagers(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    (void)sheet;
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *villager = &game->villagers.items[i];
        const int sx = origin_x + to_pixel(villager->feet.x);
        if (villager->active && sx > -VILLAGER_REACH_X - 2 && sx < view_w + VILLAGER_REACH_X + 2) {
            draw_villager_at(renderer, villager, sx, to_pixel(villager->feet.y), time);
        }
    }
}
