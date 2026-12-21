/*
 * draw_falls_cave.[ch] - The Falls Cave (see draw_falls_cave.h).
 */
#include "render/draw_falls_cave.h"

#include <math.h>

#include "core/config.h"
#include "render/backdrop_falls.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define CAVE_DARK   0x072a38
#define CAVE_MID    0x0b3c4e
#define CAVE_GLOW   0x56f0e0
#define CAVE_PINK   0xe070d8

void draw_falls_cave_back(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    if (!game->falls.present) {
        return;
    }
    const FallsLayout *lay = &game->falls.layout;
    for (int col = lay->cave_first; lay->cave_first > 0 && col <= lay->cave_last && col < game->map.cols; col++) {
        const int x = origin_x + col * TILE_SIZE;
        if (x < -TILE_SIZE || x > view_w) {
            continue;
        }
        for (int row = 0; row < game->map.rows; row++) {
            if (tilemap_is_solid(&game->map, col, row) || tilemap_get(&game->map, col, row) == TILE_LADDER || row < SCREEN_H / TILE_SIZE - 2 - FALLS_CAVE_ROWS ||
                row >= SCREEN_H / TILE_SIZE - 2) {
                continue;
            }
            for (int py = 0; py < TILE_SIZE; py++) {
                const uint32_t rgb = (py + row * TILE_SIZE) % 8 < 4 && (col + row) % 2 == 0 ? CAVE_MID : CAVE_DARK;
                fill_row(renderer, x, row * TILE_SIZE + py, TILE_SIZE, rgb_mix(rgb, CAVE_MID, py * 8));
            }
            const uint32_t h = hash2(col, row, 0xc4a1u);
            if (h % 3u == 0u) {                                                                  /* a crystal: it glows, and pulses */
                const int cx = x + 3 + (int)(h >> 8) % 10;
                const int top = row * TILE_SIZE + 2 + (int)(h >> 12) % 6;
                const uint32_t glow = (h >> 5) % 4u == 0u ? CAVE_PINK : CAVE_GLOW;
                const float pulse = 0.6f + 0.4f * sinf(time * 2.0f + (float)(h % 17u));
                for (int k = 0; k < 4; k++) {
                    fill_square(renderer, rgb_mix(CAVE_MID, glow, (int)(256.0f * pulse * (k == 0 ? 1.0f : 0.75f))), cx, top + k, 1);
                }
                fill_square(renderer, 0xffffff, cx, top, 1);
            }
        }
    }
}

void draw_falls_cave_door(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    if (!game->falls.present) {
        return;
    }
    const int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE);
    const int last = (int)floorf((float)(view_w - origin_x - 1) / (float)TILE_SIZE);
    for (int row = 0; row < game->map.rows; row++) {
        for (int col = first < 0 ? 0 : first; col <= last && col < game->map.cols; col++) {
            if (tilemap_get(&game->map, col, row) != TILE_FROST_WALL) {
                continue;
            }
            const int x = origin_x + col * TILE_SIZE;
            const int y = row * TILE_SIZE;
            const float shimmer = 0.5f + 0.5f * sinf(time * 2.4f + (float)row);
            for (int k = 0; k < TILE_SIZE; k++) {                                                /* a crack, zigzagging down the tile */
                const int cx = x + 3 + ((k * 5) % 7) + (row % 2) * 3;
                fill_square(renderer, FALLS_ICE_RIME, cx, y + k, 1);
                if (k % 4 == 0) {
                    fill_square(renderer, FALLS_ICE_DEEP, cx + 1, y + k, 1);
                }
            }
            for (int k = 0; k < 5; k++) {                                                        /* the glimmer behind it: a coin's twinkle in the ice */
                fill_square(renderer, rgb_mix(FALLS_ICE_LIT, 0xfff0a0, (int)(256.0f * shimmer)), x + 4 + 2 * k, y + 5 + (k % 3), 1);
            }
        }
    }
}
