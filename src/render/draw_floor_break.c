/*
 * draw_floor_break.[ch] - See draw_floor_break.h.
 */
#include "render/draw_floor_break.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "render/draw_dark_hole.h"
#include "render/draw_util.h"
#include "world/game_dark_hole.h"

#define DEPTH    0x140f2a
#define ICE_EDGE 0xcfe8ff

/* A jagged line running `reach` of the way out from `x`, going `dir`, down into the floor. */
static void crack(SDL_Renderer *renderer, int x, int floor_y, int dir, float reach, int look)
{
    static const int k_drop[2][20] = { { 0, 1, 1, 2, 3, 3, 4, 3, 4, 5, 6, 6, 5, 6, 7, 7, 8, 7, 8, 9 }, { 0, 0, 1, 2, 2, 1, 2, 3, 4, 4, 3, 4, 5, 5, 4, 5, 6, 6, 7, 6 } };
    const int steps = (int)(reach * 20.0f);
    for (int i = 0; i < steps; i++) {
        const int at = x + dir * i * 2;
        fill_row(renderer, at, floor_y + 1 + k_drop[look][i], 2, DEPTH);
        fill_square(renderer, ICE_EDGE, at, floor_y + 2 + k_drop[look][i], 1);
    }
}

void draw_floor_break(SDL_Renderer *renderer, const Game *game, int camera_px)
{
    const float t = game_dark_hole_time(game);
    if (t < DARK_HOLE_CRACK_TIME) {
        return;
    }
    float left, width;
    game_dark_hole_span(game, &left, &width);
    const int x = (int)left - camera_px;
    const int w = (int)width;
    const int floor_y = game->goal_row * TILE_SIZE;
    if (t >= DARK_HOLE_BREAK_TIME) {
        draw_dark_hole(renderer, x, floor_y, w, t - DARK_HOLE_BREAK_TIME);
        return;
    }
    const float grown = (t - DARK_HOLE_CRACK_TIME) / (DARK_HOLE_BREAK_TIME - DARK_HOLE_CRACK_TIME);
    const int mid = x + w / 2;
    crack(renderer, mid, floor_y, 1, grown, 0);
    crack(renderer, mid, floor_y, -1, grown, 1);
    crack(renderer, mid - 13, floor_y, 1, clampf(2.0f * grown - 1.0f, 0.0f, 0.6f), 1);
    crack(renderer, mid + 15, floor_y, -1, clampf(2.0f * grown - 1.0f, 0.0f, 0.5f), 0);
}
