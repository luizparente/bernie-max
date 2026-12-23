/*
 * draw_night_snowman.c - See draw_night_snowman.h.
 */
#include "render/draw_night_snowman.h"

#include <stdlib.h>

#include "npc/snowman.h"
#include "render/draw_night_stamp.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/sprite_snowman.h"
#include "render/sprites.h"

/* A pixel line, `lit` on top of `dark`: a twig. */
static void twig(SDL_Renderer *renderer, int x0, int y0, int x1, int y1)
{
    const int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    for (int err = dx + dy;;) {
        fill_square(renderer, 0x3b2411u, x0, y0 + 1, 1);
        fill_square(renderer, 0x7a4f2bu, x0, y0, 1);
        if (x0 == x1 && y0 == y1) {
            return;
        }
        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

static void arm(SDL_Renderer *renderer, const SnowmanPose *pose, int which, int x, int base, int dir)
{
    const int sx = x + dir * to_pixel(pose->shoulder[which].x), sy = base + to_pixel(pose->shoulder[which].y);
    const int ex = x + dir * to_pixel(pose->elbow[which].x), ey = base + to_pixel(pose->elbow[which].y);
    const int hx = x + dir * to_pixel(pose->hand[which].x), hy = base + to_pixel(pose->hand[which].y);
    const int out = hx < ex ? -1 : 1;
    twig(renderer, sx, sy, ex, ey);
    twig(renderer, ex, ey, hx, hy);
    twig(renderer, hx, hy, hx + 3 * out, hy - 2);       /* his fingers */
    twig(renderer, hx, hy, hx + 3 * out, hy + 1);
}

/* The scarf: a wrap round the neck, and its end hanging down his back. */
static void scarf(SDL_Renderer *renderer, int centre, int top, int dir)
{
    const int half = snowman_head_diameter() / 2 - 1;
    static const uint32_t k_rows[3] = { 0xf0666cu, 0xd8343cu, 0x98202cu };
    fill_row(renderer, centre - half + 1, top - 1, 2 * half - 2, 0x4a0c14u);
    for (int row = 0; row < 3; row++) {
        fill_row(renderer, centre - half - 1, top + row, 2 * half + 2, 0x4a0c14u);
        fill_row(renderer, centre - half, top + row, 2 * half, k_rows[row]);
    }
    fill_row(renderer, centre - half + 1, top + 3, 2 * half - 2, 0x4a0c14u);
    const int knot = centre - dir * (half - 2);
    for (int row = 2; row < 10; row++) {
        const int lean = -dir * (row / 4);
        fill_row(renderer, knot - 2 + lean, top + row, 5, 0x4a0c14u);
        fill_row(renderer, knot - 1 + lean, top + row, 3, row % 3 == 0 ? 0xfffaf0u : k_rows[1]);
    }
}

void draw_night_snowman(SDL_Renderer *renderer, int x, int base, int dir, float time)
{
    static SpriteDef defs[SPRITE_COUNT];
    static NightStamp body, head, hat;
    if (defs[SPRITE_SNOWMAN_HAT].paint == NULL) {
        snowman_sprites_define(defs);
    }
    const SpriteDef *b = &defs[SPRITE_SNOWMAN_BODY_0], *h = &defs[SPRITE_SNOWMAN_HEAD_FRIENDLY], *t = &defs[SPRITE_SNOWMAN_HAT];
    const bool painted = night_stamp_paint(&body, b->paint, b->arg, b->w, b->h) && night_stamp_paint(&head, h->paint, h->arg, h->w, h->h) &&
                         night_stamp_paint(&hat, t->paint, t->arg, t->w, t->h);
    if (painted) {                                              /* (no surface: no snowman) */
        const Snowman resting = { .active = true };
        SnowmanPose pose;
        snowman_pose(&resting, time, &pose);
        arm(renderer, &pose, 1, x, base, dir);
        night_stamp_draw(renderer, &body, x + dir * to_pixel(pose.body_dx) - body.w / 2, base + to_pixel(pose.lift) - (body.h - SNOWMAN_PAD_BELOW), dir < 0, 0);
        arm(renderer, &pose, 0, x, base, dir);
        night_stamp_draw(renderer, &head, x + dir * to_pixel(pose.head.x) - head.w / 2, base + to_pixel(pose.head.y) - head.h / 2, dir < 0, 0);
        scarf(renderer, x + dir * to_pixel(pose.wrap.x), base + to_pixel(pose.wrap.y) - 1, dir);
        night_stamp_draw(renderer, &hat, x + dir * to_pixel(pose.hat.x) - hat.w / 2, base + to_pixel(pose.hat.y) - hat.h, dir < 0, 0);
    }
}
