/*
 * draw_pups.[ch] - The Snow Fort's captive pups (see draw_pups.h).
 */
#include "render/draw_pups.h"

#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "render/draw_barney.h"
#include "render/draw_util.h"
#include "render/shape_canvas.h"

#define OUTLINE 0x141830
#define MID_UP  10              /* the shape box's middle is this far above the feet */
#define WHITE   0xf4f8ff
#define WHITE_SH 0xc4d2e8
#define PINK    0xf08aa0
#define DARK    0x1c1c2c
#define BAR     0xcfeaf8
#define BAR_LIT 0xffffff
#define BAR_DEEP 0x6fa8d0
#define FROST   0xf4fbff

/* Coats: main, shade, dark (ears and the saddle). */
static const uint32_t k_coat[VILLAGER_VARIANTS][3] = {
    { 0x8a98ae, 0x5f6c84, 0x3c4660 },       /* husky grey */
    { 0xc89458, 0x9a6a38, 0x6a4424 },       /* tan */
    { 0x4a4e60, 0x30344a, 0x1c2034 },       /* black */
    { 0xd8b888, 0xb08c5c, 0x84623c },       /* cream */
};

/* An ellipse of the pup at `up` px over the feet and `across` px from its middle, painted into the shape box (y runs down). */
#define PUP_SCALE 1.3f          /* the pup is drawn this much bigger than its first design: a caged one was too small to see (the user, 2026-12-20) */

static void blob(float across, float up, float rx, float ry, uint32_t colour, int depth, int group)
{
    across *= PUP_SCALE;
    up *= PUP_SCALE;
    rx *= PUP_SCALE;
    ry *= PUP_SCALE;
    for (int dy = -(int)ceilf(ry); dy <= (int)ceilf(ry); dy++) {
        for (int dx = -(int)ceilf(rx); dx <= (int)ceilf(rx); dx++) {
            const float nx = (float)dx / rx;
            const float ny = (float)dy / ry;
            if (nx * nx + ny * ny <= 1.0f) {
                shape_set((int)lroundf(across) + dx, MID_UP - (int)lroundf(up) - dy, (int)colour, depth, group);
            }
        }
    }
}

static void pup(SDL_Renderer *renderer, int variant, int sx, int sy, float hop, float wag, bool free_pup)
{
    const uint32_t *coat = k_coat[variant % VILLAGER_VARIANTS];
    shape_begin(PUP_RADIUS);
    const float lift = hop;
    blob(6.0f + wag, 4.0f + lift, 1.6f, 4.0f, coat[1], 4, 1);                      /* the tail, curled up behind: it wags */
    blob(0.0f, 4.0f + lift, 5.0f, 4.2f, coat[0], 3, 2);                              /* the body */
    blob(0.0f, 3.2f + lift, 2.8f, 3.2f, WHITE, 2, 3);                                /* the white chest */
    blob(-4.0f, 0.8f + lift, 2.2f, 1.3f, WHITE, 2, 4);                               /* paws */
    blob(4.0f, 0.8f + lift, 2.2f, 1.3f, WHITE, 2, 5);
    blob(0.0f, 10.0f + lift, 5.4f, 4.6f, coat[0], 1, 6);                             /* the head */
    blob(0.0f, 7.6f + lift, 3.0f, 2.6f, WHITE, 0, 7);                                /* the white muzzle */
    blob(-4.2f, 13.6f + lift, 1.9f, 3.0f, coat[2], 1, 8);                            /* ears, pricked */
    blob(4.2f, 13.6f + lift, 1.9f, 3.0f, coat[2], 1, 9);
    blob(-4.2f, 13.0f + lift, 0.8f, 1.6f, PINK, 0, 8);
    blob(4.2f, 13.0f + lift, 0.8f, 1.6f, PINK, 0, 9);
    blob(0.0f, 12.6f + lift, 1.2f, 1.6f, coat[1], 0, 6);                             /* a blaze between the eyes */
    shape_set(-3, MID_UP - (int)lroundf((11.0f + lift) * PUP_SCALE), DARK, 0, 10);                  /* eyes */
    shape_set(3, MID_UP - (int)lroundf((11.0f + lift) * PUP_SCALE), DARK, 0, 11);
    shape_set(-3, MID_UP - (int)lroundf((10.0f + lift) * PUP_SCALE), DARK, 0, 10);                /* (the eyes are two px tall) */
    shape_set(3, MID_UP - (int)lroundf((10.0f + lift) * PUP_SCALE), DARK, 0, 11);
    shape_set(-3, MID_UP - (int)lroundf((12.2f + lift) * PUP_SCALE), WHITE, 0, 10);                 /* ...with a glint */
    shape_set(3, MID_UP - (int)lroundf((12.2f + lift) * PUP_SCALE), WHITE, 0, 11);
    shape_set(0, MID_UP - (int)lroundf((8.8f + lift) * PUP_SCALE), DARK, 0, 12);                    /* nose */
    shape_set(-1, MID_UP - (int)lroundf((8.8f + lift) * PUP_SCALE), DARK, 0, 12);
    if (free_pup) {
        shape_set(0, MID_UP - (int)lroundf((6.0f + lift) * PUP_SCALE), PINK, 0, 13);                /* a tongue out: it is happy */
        shape_set(0, MID_UP - (int)lroundf((5.0f + lift) * PUP_SCALE), PINK, 0, 13);
    }
    const SDL_Rect above_floor = { sx - 4 * PUP_RADIUS, sy - 4 * PUP_RADIUS, 8 * PUP_RADIUS, 4 * PUP_RADIUS };       /* the rows over the floor line only: the ink round his paws never lies under them, on the snow (the user, 2026-12-20) */
    SDL_RenderSetClipRect(renderer, &above_floor);
    shape_end(renderer, sx, sy - MID_UP, OUTLINE, 40);
    SDL_RenderSetClipRect(renderer, NULL);
}

#define ALCOVE      0x7a5a3c      /* a warm, lamp-lit straw wall: the dungeon is blue and dark, so a pup of any coat stands out from it */
#define ALCOVE_LIT  0x9a7850
#define ALCOVE_DEEP 0x5a4028
#define CELL_H      28
#define CELL_HALF   11

/* The cell's back: a dark alcove behind the pup (so he stands out from the wall, whatever colour his coat), with a few lit flecks of dither. */
void draw_pup_cell_back(SDL_Renderer *renderer, int half, int sx, int sy)
{
    for (int py = 0; py < CELL_H; py++) {
        for (int px = -half + 1; px < half; px++) {
            fill_square(renderer, py % 5 == 0 ? ALCOVE_DEEP : (((px + py) % 4 == 0 && py % 2 == 1) ? ALCOVE_LIT : ALCOVE), sx + px, sy - py - 1, 1);   /* planks, with a speckle of light */
        }
    }
}

/* The cell's front, over the pup: two ice posts and a frosted lintel and sill, and two THIN bars (two px) well out at either side, so his face, chest and paws show between them;
 * as it cracks the bars shake and drop out one by one. */
void draw_pup_cell_front(SDL_Renderer *renderer, int half, int sx, int sy, float crack, float time)
{
    const int bar_x[2] = { 4 - half, half - 5 };
    const int dropped = (int)(crack * 2.0f + 0.5f);
    for (int b = 0; b < 2; b++) {
        if (b < dropped) {
            continue;
        }
        const int shake = crack > 0.0f ? (((int)(time * 40.0f) + b) % 2) : 0;
        const int bx = sx + bar_x[b] + shake;
        for (int py = 0; py < CELL_H; py++) {
            fill_square(renderer, py % 7 == 4 ? BAR_LIT : BAR, bx, sy - py - 1, 1);
            fill_square(renderer, BAR_DEEP, bx + 1, sy - py - 1, 1);
        }
        if (crack > 0.0f && b == 0) {                                               /* a crack running up a bar */
            fill_square(renderer, OUTLINE, bx, sy - 9, 1);
            fill_square(renderer, OUTLINE, bx + 1, sy - 12, 1);
            fill_square(renderer, OUTLINE, bx, sy - 15, 1);
        }
    }
    for (int side = -1; side <= 1; side += 2) {                                    /* the posts at either side */
        const int px = sx + side * half - (side < 0 ? 1 : 0);
        for (int py = 0; py < CELL_H; py++) {
            fill_square(renderer, OUTLINE, px - 1, sy - py - 1, 1);
            fill_square(renderer, OUTLINE, px + 2, sy - py - 1, 1);
            fill_square(renderer, BAR_LIT, px, sy - py - 1, 1);
            fill_square(renderer, BAR_DEEP, px + 1, sy - py - 1, 1);
        }
    }
    for (int px = -half - 2; px <= half + 2; px++) {                     /* the lintel and the sill, with a drift of snow on it */
        fill_square(renderer, OUTLINE, sx + px, sy - CELL_H - 2, 1);
        fill_square(renderer, BAR_DEEP, sx + px, sy - CELL_H - 1, 1);
        fill_square(renderer, FROST, sx + px, sy - CELL_H - 3, 1);
        fill_square(renderer, BAR_DEEP, sx + px, sy - 1, 1);
    }
}

void draw_pup_at(SDL_Renderer *renderer, VillagerPose pose, int sx, int sy, float time)
{
    const bool free_pup = pose.state == VILLAGER_FREE;
    const float wag = free_pup ? sinf(time * 22.0f) * 1.6f : sinf(time * 3.0f) * 0.5f;
    if (!free_pup) {
        draw_pup_cell_back(renderer, CELL_HALF, sx, sy);
    }
    pup(renderer, pose.variant, sx, sy, pose.hop, wag, free_pup);
    if (!free_pup) {
        draw_pup_cell_front(renderer, CELL_HALF, sx, sy, pose.crack, time);
    }
}

void draw_pups(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *villager = &game->villagers.items[i];
        if (!villager->active) {
            continue;
        }
        const int sx = origin_x + to_pixel(villager->feet.x);
        if (sx < -PUP_RADIUS - 2 || sx > view_w + PUP_RADIUS + 2) {
            continue;
        }
        if (villager->barney) {
            if (villager->state != VILLAGER_FREE) {                         /* (out of it, he is where he is: draw_barney) */
                draw_barney_captive_at(renderer, sheet, sx, to_pixel(villager->feet.y), villager_pose(villager).crack, time);
            }
            continue;
        }
        draw_pup_at(renderer, villager_pose(villager), sx, to_pixel(villager->feet.y), time + (float)i);
    }
}
