/*
 * draw_holly_shield.c - The Holly Shield (see draw_holly_shield.h).
 */
#include "render/draw_holly_shield.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"

#define WOOD_LIGHT  0xe0a868
#define WOOD        0xb4783c
#define WOOD_DARK   0x7a4a24
#define WOOD_GROOVE 0x5a3418
#define HOLLY_LIGHT 0x6ccf5c
#define HOLLY       0x2f8a4a
#define HOLLY_DARK  0x1d5a32
#define BERRY       0xe0332c
#define BERRY_GLINT 0xff9a84
#define SILVER      0xf0f4fc
#define SILVER_DARK 0x9aa8c0
#define INK         0x141830
#define SPARK_WHITE 0xffffff
#define SPARK_GOLD  0xffe080

/* A round shield of `radius` (<= 7) centred on (cx, cy): holly rim with three berries, planked wood, a silver star at the boss. */
static void paint_shield(SDL_Renderer *renderer, int cx, int cy, int radius)
{
    const float r_wood = (float)radius * 0.72f;
    for (int y = -radius - 1; y <= radius + 1; y++) {
        for (int x = -radius - 1; x <= radius + 1; x++) {
            const float d = sqrtf((float)(x * x + y * y));
            uint32_t rgb;
            if (d > (float)radius + 0.6f) {
                continue;
            }
            const float lit = (float)(x - y) / (float)(2 * radius);                       /* light from the upper right */
            if (d > (float)radius - 0.2f) {
                rgb = INK;                                                                 /* the outline */
            } else if (d > r_wood) {
                const int leaf = (int)floorf(atan2f((float)y, (float)x) * 2.8f + 20.0f);   /* a ring of leaves: light on the upper right */
                rgb = lit > 0.25f ? HOLLY_LIGHT : ((leaf & 1) ? HOLLY : (lit < -0.25f ? HOLLY_DARK : HOLLY));
            } else if (d <= 1.6f) {
                rgb = (x == 0 || y == 0 || abs(x) == abs(y)) ? SILVER : SILVER_DARK;       /* the boss: a star */
            } else {
                rgb = (x % 3 == 0) ? WOOD_GROOVE : (lit > 0.3f ? WOOD_LIGHT : (lit < -0.3f ? WOOD_DARK : WOOD));
            }
            fill_square(renderer, rgb, cx + x, cy + y, 1);
        }
    }
    /* three red berries on the rim */
    for (int i = 0; i < 3; i++) {
        const int bx = cx + (int)lroundf((float)(radius - 1) * (i == 0 ? 0.0f : (i == 1 ? 0.8f : -0.8f)));
        const int by = cy + (int)lroundf((float)(radius - 1) * (i == 0 ? -0.9f : 0.5f));
        fill_square(renderer, BERRY, bx, by, 1);
        fill_square(renderer, BERRY_GLINT, bx + 1, by - 1, 1);
    }
}

void draw_shield_item(SDL_Renderer *renderer, const SpriteSheet *sheet, const FireLanternPickup *item, int origin_x, int view_w, float time)
{
    (void)sheet;
    if (!item->active || !item->shield) {
        return;
    }
    const int x = origin_x + to_pixel(item->base.x);
    if (x > view_w + 20 || x < -20) {
        return;
    }
    const int floor_y = to_pixel(item->base.y);
    for (int row = 0; row < 19; row++) {                                                   /* the weapon rack: two posts, a crossbar, a low shelf */
        fill_square(renderer, row % 5 == 4 ? WOOD_GROOVE : WOOD_DARK, x - 9, floor_y - 1 - row, 1);
        fill_square(renderer, WOOD, x - 8, floor_y - 1 - row, 1);
        fill_square(renderer, WOOD, x + 7, floor_y - 1 - row, 1);
        fill_square(renderer, WOOD_LIGHT, x + 8, floor_y - 1 - row, 1);
    }
    fill_row(renderer, x - 10, floor_y - 20, 20, WOOD);
    fill_row(renderer, x - 10, floor_y - 21, 20, WOOD_LIGHT);
    fill_row(renderer, x - 10, floor_y - 19, 20, WOOD_DARK);
    fill_row(renderer, x - 9, floor_y - 6, 18, WOOD_DARK);
    fill_row(renderer, x - 9, floor_y - 7, 18, WOOD);
    const int bob = (int)floorf(0.5f + 0.5f * sinf(time * 2.4f));
    paint_shield(renderer, x, floor_y - 13 - bob, 7);
    for (int i = 0; i < 4; i++) {                                                          /* it twinkles, so it is not passed by */
        const float phase = fmodf(time * 0.9f + (float)i * 0.25f, 1.0f);
        const int sx = x + (int)lroundf(cosf((float)i * 1.57f + time) * 11.0f);
        const int sy = floor_y - 14 - (int)lroundf(phase * 7.0f) + (int)lroundf(sinf((float)i * 1.57f + time) * 3.0f);
        if (phase < 0.7f) {
            fill_square(renderer, i % 2 == 0 ? SPARK_WHITE : SPARK_GOLD, sx, sy, 1);
        }
    }
}

void draw_held_shield(SDL_Renderer *renderer, const SpriteSheet *sheet, const Player *player, int origin_x, float time)
{
    (void)sheet;
    (void)time;
    if (!player->has_lantern || !player->lantern_is_shield) {
        return;
    }
    const int dir = (int)player->facing;
    const bool dashing = player->shield_dash > 0.0f;
    const int bx = origin_x + to_pixel(player->body.pos.x + player->body.size.x / 2.0f);   /* his middle: the shield is held on his torso, half of it over him (the user, 2026-12-20) */
    const int by = to_pixel(player->body.pos.y);
    int cx = bx + dir * 1;
    int cy = by + 14;                                                                      /* carried at his side, low over his hip */
    int radius = 5;
    if (player->shield_up || dashing) {
        cx = bx + dir * (dashing ? 8 : 6);                                                 /* raised: its back half over his chest and arm, its front half past his body */
        cy = by + 10;
        radius = 7;
    }
    if (dashing) {
        for (int i = 0; i < 3; i++) {                                                      /* speed lines behind him */
            fill_row(renderer, cx - dir * (14 + i * 5) - (dir > 0 ? 6 : 0), cy - 5 + i * 5, 7, 0xdce8f4);
        }
    }
    paint_shield(renderer, cx, cy, radius);
    if (player->shield_glance > 0.0f) {                                                    /* a projectile glanced off: a spark on the rim */
        const int sx = cx + dir * (radius + 1);
        const int reach = 2 + (int)(player->shield_glance * 12.0f);
        fill_square(renderer, SPARK_WHITE, sx, cy - 1, 1);
        for (int i = 1; i <= reach; i++) {
            fill_square(renderer, SPARK_GOLD, sx + dir * i, cy - 1, 1);
            fill_square(renderer, SPARK_GOLD, sx + dir * (i / 2), cy - 1 - i, 1);
            fill_square(renderer, SPARK_WHITE, sx + dir * (i / 2), cy - 1 + i, 1);
        }
    }
}
