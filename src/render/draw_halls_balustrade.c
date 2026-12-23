/*
 * draw_halls_balustrade.[ch] - The staircases' balustrade (see draw_halls_balustrade.h). Lit from the upper right.
 */
#include "render/draw_halls_balustrade.h"

#include "core/config.h"
#include "render/draw_util.h"

#define INK        0x1c1640
#define GOLD_HI    0xfff0a0
#define GOLD       0xe6ae32
#define GOLD_DEEP  0x94601a
#define PEARL_HI   0xfbfbff
#define PEARL      0xd4d8f4
#define PEARL_SH   0x8c8cc4
#define RAIL_UP    14           /* the handrail's top, above the treads */

/* A turned baluster from its tread at `foot` (the first row under it) up to `top`: a plinth, a swelling belly, a thin neck. */
static void baluster(SDL_Renderer *renderer, int cx, int top, int foot)
{
    const int tall = foot - top;
    for (int k = 0; k < tall; k++) {
        const int up = k;                                   /* rows above the foot */
        int half = 1;
        if (up < 2) {
            half = 2;
        } else if (up >= 3 && up < tall / 2) {
            half = 2;
        } else if (up >= tall - 2) {
            half = 2;
        }
        const int y = foot - 1 - k;
        fill_row(renderer, cx - half - 1, y, 2 * half + 3, INK);
        fill_row(renderer, cx - half, y, 2 * half + 1, PEARL);
        fill_square(renderer, PEARL_HI, cx + half, y, 1);
        fill_square(renderer, PEARL_SH, cx - half, y, 1);
        if (up == 2 || up == tall - 3) {
            fill_row(renderer, cx - half, y, 2 * half + 1, GOLD);
        }
    }
}

/* A newel post standing on `foot`, its cap at `top`, a ball of crystal on it. */
static void newel(SDL_Renderer *renderer, int cx, int top, int foot)
{
    for (int y = top; y < foot; y++) {
        fill_row(renderer, cx - 4, y, 9, INK);
        fill_row(renderer, cx - 3, y, 7, PEARL);
        fill_row(renderer, cx + 1, y, 3, PEARL_HI);
        fill_row(renderer, cx - 3, y, 2, PEARL_SH);
    }
    for (int k = 0; k < 2; k++) {                           /* gold bands at the head and the foot */
        const int y = k == 0 ? top + 2 : foot - 4;
        fill_row(renderer, cx - 3, y, 7, GOLD_HI);
        fill_row(renderer, cx - 3, y + 1, 7, GOLD_DEEP);
    }
    fill_row(renderer, cx - 5, top - 2, 11, INK);
    fill_row(renderer, cx - 4, top - 1, 9, GOLD);
    fill_row(renderer, cx + 1, top - 1, 4, GOLD_HI);
    static const int k_ball[8] = { 1, 2, 3, 3, 3, 3, 2, 1 };
    for (int r = 0; r < 8; r++) {
        const int y = top - 10 + r;
        fill_row(renderer, cx - k_ball[r] - 1, y, 2 * k_ball[r] + 3, INK);
        fill_row(renderer, cx - k_ball[r], y, 2 * k_ball[r] + 1, r > 4 ? 0x64aee8 : 0xa4e0fa);
        fill_square(renderer, r < 4 ? 0xffffff : 0xa4e0fa, cx + k_ball[r] - 1, y, 1);
    }
    fill_row(renderer, cx - 1, top - 11, 3, INK);
}

/* The handrail's top row `at` px from the left end: along the line of the nosings, level over the top tread. */
static int rail_at(int at, int floor_y, int run, int rise, BalustradeRun way)
{
    if (way == BALUSTRADE_LEVEL) {
        return floor_y - RAIL_UP;
    }
    const int along = way == BALUSTRADE_DOWN ? run - at : at;
    const int climbed = rise * along / run;
    return floor_y - RAIL_UP - TILE_SIZE - (climbed > rise - TILE_SIZE ? rise - TILE_SIZE : climbed);
}

void draw_halls_balustrade(SDL_Renderer *renderer, int x, int floor_y, int run, int rise, BalustradeRun way)
{
    if (run < TILE_SIZE) {
        return;
    }
    const int climb = way == BALUSTRADE_LEVEL ? 0 : rise;
    for (int at = 4; at < run - 2; at += 8) {
        const int tread = (way == BALUSTRADE_DOWN ? run - 1 - at : at) / TILE_SIZE;
        const int foot = way == BALUSTRADE_LEVEL ? floor_y : floor_y - (tread + 1) * TILE_SIZE;
        baluster(renderer, x + at, rail_at(at, floor_y, run, rise, way) + 3, foot);
    }
    for (int at = 0; at <= run; at++) {
        const int y = rail_at(at, floor_y, run, rise, way);
        fill_square(renderer, INK, x + at, y - 1, 1);
        fill_square(renderer, GOLD_HI, x + at, y, 1);
        fill_square(renderer, GOLD, x + at, y + 1, 1);
        fill_square(renderer, PEARL_HI, x + at, y + 2, 1);
        fill_square(renderer, PEARL, x + at, y + 3, 1);
        fill_square(renderer, PEARL_SH, x + at, y + 4, 1);
        fill_square(renderer, INK, x + at, y + 5, 1);
    }
    /* the newels: the low end's stands on the floor before the first tread, the high end's on the top tread */
    const int low_foot = floor_y, high_foot = floor_y - climb;
    const int left_top = rail_at(0, floor_y, run, rise, way) - 3, right_top = rail_at(run, floor_y, run, rise, way) - 3;
    newel(renderer, x, left_top, way == BALUSTRADE_DOWN ? high_foot : low_foot);
    newel(renderer, x + run, right_top, way == BALUSTRADE_UP ? high_foot : low_foot);
}
