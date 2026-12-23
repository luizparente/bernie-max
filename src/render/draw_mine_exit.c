/*
 * draw_mine_exit.c - The way out of Abandoned Mine (see draw_mine_exit.h).
 */
#include "render/draw_mine_exit.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "render/draw_util.h"
#include "render/draw_layer.h"
#include "render/soft_glow.h"

#define IRON_LIT   0x8d97ab
#define IRON       0x56607a
#define IRON_DARK  0x262c3c
#define PLANK      0x7a5a3c
#define PLANK_DARK 0x4a3424
#define DAY_RGB    0xc8e2ffu

#define CAGE_HALF_W   14
#define CAGE_HEIGHT   40
#define SHAFT_HALF_W  40

void draw_mine_cage(SDL_Renderer *renderer, const Game *game, int origin_x, float time)
{
    if (!game->mine.present || !game->has_goal) {
        return;
    }
    const int cx = origin_x + game->goal_col * TILE_SIZE + TILE_SIZE / 2;
    const int floor = game->goal_row * TILE_SIZE;
    const int sway = (int)(sinf(time * 1.4f) * 0.9f);
    fill_row(renderer, cx - CAGE_HALF_W, floor - 2, 2 * CAGE_HALF_W + 1, PLANK);                    /* the floor boards */
    fill_row(renderer, cx - CAGE_HALF_W, floor - 1, 2 * CAGE_HALF_W + 1, PLANK_DARK);
    for (int plank = -CAGE_HALF_W + 4; plank < CAGE_HALF_W; plank += 5) {
        fill_square(renderer, IRON_DARK, cx + plank, floor - 2, 1);
    }
    for (int side = -1; side <= 1; side += 2) {                                                     /* the iron frame: two posts with a rail across, a gate's bars between */
        const int x = cx + side * CAGE_HALF_W;
        for (int row = 0; row < CAGE_HEIGHT; row++) {
            fill_row(renderer, x - 1, floor - 3 - row, 3, side < 0 ? IRON_DARK : IRON);
            fill_row(renderer, x + (side > 0 ? 0 : 1), floor - 3 - row, 1, IRON_LIT);
        }
    }
    fill_row(renderer, cx - CAGE_HALF_W, floor - 3 - CAGE_HEIGHT, 2 * CAGE_HALF_W + 1, IRON);       /* the crown */
    fill_row(renderer, cx - CAGE_HALF_W, floor - 4 - CAGE_HEIGHT, 2 * CAGE_HALF_W + 1, IRON_LIT);
    for (int bar = -CAGE_HALF_W + 6; bar < CAGE_HALF_W - 3; bar += 6) {                             /* the bars of the back, behind the pole */
        for (int row = 6; row < CAGE_HEIGHT - 2; row++) {
            fill_square(renderer, IRON_DARK, cx + bar, floor - 3 - row, 1);
        }
    }
    for (int link = 0; link < 40; link++) {                                                         /* the hoisting chains: up out of sight, swaying a hair */
        const int y = floor - 5 - CAGE_HEIGHT - link * 3;
        fill_square(renderer, link & 1 ? IRON_LIT : IRON, cx - CAGE_HALF_W + 1 + sway, y, 1);
        fill_square(renderer, link & 1 ? IRON_LIT : IRON, cx + CAGE_HALF_W - 1 + sway, y, 1);
    }
}

void draw_mine_daylight(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    if (!game->mine.present || !game->has_goal) {
        return;
    }
    const int cx = origin_x + game->goal_col * TILE_SIZE + TILE_SIZE / 2;
    if (cx < -SHAFT_HALF_W - 4 || cx > view_w + SHAFT_HALF_W + 4) {
        return;
    }
    const float swell = clampf((float)game->clear_ticks / (float)(3 * TICKS_PER_SECOND), 0.0f, 1.0f);            /* it floods in once the pole is touched */
    const int floor = game->goal_row * TILE_SIZE;
    const float shimmer = 0.9f + 0.1f * sinf(time * 1.9f);
    for (int y = CAVE_ROOF_ROWS * TILE_SIZE; y < floor; y++) {
        const float down = (float)(y - CAVE_ROOF_ROWS * TILE_SIZE) / (float)(floor - CAVE_ROOF_ROWS * TILE_SIZE);
        const int half = (int)((float)SHAFT_HALF_W * (0.45f + 0.55f * down) * (1.0f + 0.5f * swell));            /* a cone: narrow at the hatch above, wide at the floor */
        const float level = (0.34f + 0.5f * swell) * shimmer * (1.0f - 0.55f * down);
        for (int x = -half; x <= half; x++) {
            const float edge = 1.0f - (float)abs(x) / (float)(half + 1);
            const float v = level * edge;
            const int alpha = soft_glow_alpha(v, 255.0f, cx + x, y);                                            /* fading as every glow does */
            if (alpha > 0) {
                draw_layer_add(renderer, cx + x, y, DAY_RGB, alpha);
            }
        }
    }
}
