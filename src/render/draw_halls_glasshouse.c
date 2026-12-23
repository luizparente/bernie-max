/*
 * draw_halls_glasshouse.[ch] - The Frozen Conservatory's glass walls (see draw_halls_glasshouse.h).
 */
#include "render/draw_halls_glasshouse.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"

#define INK        0x140f34
#define SILVER_HI  0xf4f8ff
#define SILVER     0xb4bce4
#define SILVER_LO  0x6870a8
#define GOLD       0xc89428
#define GOLD_HI    0xfff0a0
#define GLASS      0x8cd8e0
#define GLASS_HI   0xd8fcff
#define STEM       0x5cb0b8
#define LEAF       0x9ce4d8
#define PANE       32       /* a pane and its post */

/* A post of the frame, lit from the upper right, with a gold collar at the springing of the arches. */
static void post(SDL_Renderer *renderer, int x, int top, int bottom, int spring)
{
    for (int y = top; y < bottom; y++) {
        fill_square(renderer, INK, x - 2, y, 1);
        fill_square(renderer, SILVER_LO, x - 1, y, 1);
        fill_square(renderer, SILVER, x, y, 1);
        fill_square(renderer, SILVER_HI, x + 1, y, 1);
        fill_square(renderer, INK, x + 2, y, 1);
    }
    fill_row(renderer, x - 3, spring - 1, 7, INK);
    fill_row(renderer, x - 2, spring, 5, GOLD_HI);
    fill_row(renderer, x - 2, spring + 1, 5, GOLD);
    fill_row(renderer, x - 3, spring + 2, 7, INK);
}

/* One pane from x (its left post) to x + PANE: a pale dithered tint, thicker at the edges, two glints, a rounded arch at the head, a rail low down and frost in the lower corners. */
static void pane(SDL_Renderer *renderer, int x, int top, int bottom)
{
    const int spring = top + PANE / 2;
    for (int y = top; y < bottom; y++) {
        for (int dx = 2; dx < PANE - 1; dx++) {
            const bool edge = dx < 5 || dx > PANE - 6;
            if (edge ? dx % 2 == 0 && (dx + y) % 4 == 0 : (dx + 3 * y) % 24 == 0) {
                fill_square(renderer, GLASS, x + dx, y, 1);
            }
        }
    }
    for (int i = 0; i < 14; i++) {
        fill_square(renderer, GLASS_HI, x + 7 + i, spring + 24 - i, 1);
        if (i < 8) {
            fill_square(renderer, GLASS_HI, x + 13 + i, spring + 26 - i, 1);
        }
    }
    for (int dx = 2; dx < PANE - 1; dx++) {                     /* the arch */
        const float off = ((float)dx - (float)PANE / 2.0f) / ((float)PANE / 2.0f);
        const int y = spring - (int)lroundf(sqrtf(fmaxf(0.0f, 1.0f - off * off)) * (float)(PANE / 2 - 3));
        fill_square(renderer, INK, x + dx, y - 1, 1);
        fill_square(renderer, off > 0.0f ? SILVER_HI : SILVER, x + dx, y, 1);
        fill_square(renderer, SILVER_LO, x + dx, y + 1, 1);
    }
    fill_row(renderer, x + 2, bottom - 14, PANE - 3, INK);
    fill_row(renderer, x + 2, bottom - 13, PANE - 3, SILVER);
    fill_row(renderer, x + 2, bottom - 12, PANE - 3, SILVER_LO);
    for (int r = 0; r < 6; r++) {
        for (int c = 0; c < 6 - r; c++) {
            if ((r + c) % 2 == 0 || c == 0 || r == 0) {
                fill_square(renderer, SILVER_HI, x + 3 + c, bottom - 1 - r, 1);
                fill_square(renderer, SILVER_HI, x + PANE - 3 - c, bottom - 1 - r, 1);
            }
        }
    }
}

/* A frozen vine hung from the roof: leaves of ice either side and a frost flower at its end, stirring a little. */
static void vine(SDL_Renderer *renderer, int x, int top, int len, bool rose, float time)
{
    int at = x;
    for (int y = 0; y < len; y++) {
        at = x + (int)lroundf(sinf((float)y * 0.45f + (float)(x % 7)) * 1.6f + sinf(time * 0.9f + (float)x) * (float)y / (float)len);
        fill_square(renderer, STEM, at, top + y, 1);
        if (y % 6 == 3) {
            const int side = y % 12 == 3 ? -1 : 1;
            fill_row(renderer, at + (side < 0 ? -3 : 1), top + y, 3, LEAF);
            fill_square(renderer, GLASS_HI, at + side * 2, top + y - 1, 1);
        }
    }
    const uint32_t petal = rose ? 0xf48cbc : 0xc0a0f0;
    fill_row(renderer, at - 1, top + len, 3, petal);
    fill_row(renderer, at - 2, top + len + 1, 5, petal);
    fill_row(renderer, at - 1, top + len + 2, 3, petal);
    fill_square(renderer, SILVER_HI, at, top + len + 1, 1);
}

void draw_halls_glasshouse(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    const HallsLayout *layout = &game->halls.layout;
    for (int i = 0; i < layout->part_count; i++) {
        if (layout->parts[i].kind != HPART_CONSERVATORY) {
            continue;
        }
        const int left = origin_x + (layout->parts[i].col + HALLS_GLASS_FROM_COL) * TILE_SIZE;
        const int panes = (HALLS_GLASS_TO_COL - HALLS_GLASS_FROM_COL) * TILE_SIZE / PANE;
        const int top = (HALLS_LOFT_ROOF_ROW + 1) * TILE_SIZE, bottom = HALLS_LOFT_FLOOR_ROW * TILE_SIZE;
        for (int k = 0; k <= panes; k++) {
            const int x = left + k * PANE;
            if (x + PANE < 0 || x > view_w) {
                continue;
            }
            if (k < panes) {
                pane(renderer, x, top, bottom);
                vine(renderer, x + 9 + k * 5 % 14, top, 10 + k * 7 % 17, k % 2 == 0, time);
            }
            post(renderer, x, top, bottom, top + PANE / 2);
        }
    }
}
