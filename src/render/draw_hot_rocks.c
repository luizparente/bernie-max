/*
 * draw_hot_rocks.[ch] - The volcanic rock spikes (see draw_hot_rocks.h).
 */
#include "render/draw_hot_rocks.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define INK     0x0e1622
#define ROCK_HI 0xf4d4dc
#define ROCK    0x9a7898
#define ROCK_M  0x644c74
#define ROCK_SH 0x2c2040
#define CRUST   0xf8a858
#define CRUST_D 0xb04c40

/* One shard: `half` px each side of `cx` at its foot, `tall` high, its point leaning by `lean`. */
static void shard(SDL_Renderer *renderer, int cx, int floor_y, int half, int tall, int lean)
{
    for (int k = 0; k < tall; k++) {
        const float t = (float)k / (float)tall;
        const int w = (int)lroundf((float)half * (1.0f - t));
        const int x = cx + (int)lroundf((float)lean * t * t);
        const int y = floor_y - 1 - k;
        fill_square(renderer, INK, x - w - 1, y, 1);
        fill_square(renderer, INK, x + w + 1, y, 1);
        for (int dx = -w; dx <= w; dx++) {
            const bool ridge = dx > w / 3;
            uint32_t rgb = ridge ? (dx == w ? ROCK_HI : ROCK) : (dx < -w / 3 ? ROCK_SH : ROCK_M);
            if (hash2((x + dx) / 2, y / 3, 0x50bau) % 7u == 0u) {
                rgb = ridge ? ROCK_M : ROCK_SH;
            }
            fill_square(renderer, rgb, x + dx, y, 1);
        }
    }
    const int tip = cx + lean;
    fill_square(renderer, INK, tip, floor_y - tall - 2, 1);
    fill_square(renderer, 0xfff4e4, tip, floor_y - tall - 1, 1);
    fill_square(renderer, ROCK_HI, tip, floor_y - tall, 1);
}

void draw_hot_rocks(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w)
{
    for (int i = 0; i < MAX_SPIKES; i++) {
        const Spike *spike = &game->hotsprings.spikes.items[i];
        if (!spike->active) {
            continue;
        }
        const int x = origin_x + to_pixel(spike->feet.x);
        const int floor_y = to_pixel(spike->feet.y);
        if (x > view_w || x + spike->tiles * TILE_SIZE < 0) {
            continue;
        }
        for (int t = 0; t < spike->tiles; t++) {
            const int left = x + t * TILE_SIZE;
            const int odd = (t + spike->variant) & 1;
            shard(renderer, left + 3, floor_y, 3, 9 + odd * 2, -2);
            shard(renderer, left + 12, floor_y, 3, 10 - odd * 2, 2);
            shard(renderer, left + 8, floor_y, 4, 15 - odd, odd != 0 ? -1 : 1);
            for (int k = 0; k < TILE_SIZE; k++) {                        /* the hot crust they stand in */
                const uint32_t h = hash2(left - x + k, 1, 0xc4a5u);
                fill_square(renderer, h % 3u == 0u ? CRUST : (h % 3u == 1u ? CRUST_D : INK), left + k, floor_y - 1, 1);
                if (h % 5u == 0u) {
                    fill_square(renderer, CRUST_D, left + k, floor_y - 2, 1);
                }
            }
        }
    }
}
