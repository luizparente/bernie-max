/*
 * draw_hot_pools.[ch] - The scalding pools (see draw_hot_pools.h).
 */
#include "render/draw_hot_pools.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/hot_puff.h"
#include "render/paint.h"

#define INK    0x0e1622
#define FROTH  0xfffcec
#define FOAM   0xdcf8dc
#define SKIN   0xb4ecd0

/* Milky jade, from the lit surface down into the dark. */
static const uint32_t k_water[5] = { 0x9ce4c8, 0x72ccb6, 0x4eaca8, 0x35848e, 0x225a70 };

static void body(SDL_Renderer *renderer, int x0, int x1, int top, int bottom, float time)
{
    for (int y = top + 2; y < bottom; y++) {
        const float depth = (float)(y - top) / 7.0f;                      /* a new tone every seven rows, dithered across */
        for (int x = x0; x < x1; x++) {
            const float swirl = sinf((float)x * 0.11f + time * 0.9f + (float)y * 0.23f) * 0.45f + sinf((float)x * 0.047f - time * 0.5f - (float)y * 0.31f) * 0.45f;
            const float at = depth + swirl;
            int idx = (int)floorf(at);
            if (((float)bayer4(x, y) + 0.5f) / 16.0f < at - (float)idx) {
                idx++;
            }
            idx = idx < 0 ? 0 : (idx > 4 ? 4 : idx);
            fill_square(renderer, k_water[idx], x, y, 1);
        }
    }
}

static void surface(SDL_Renderer *renderer, int x0, int x1, int top, float time)
{
    for (int x = x0; x < x1; x++) {
        const int swell = (int)lroundf(sinf((float)x * 0.19f + time * 2.2f) * 0.7f);
        fill_square(renderer, FROTH, x, top + swell, 1);
        fill_square(renderer, (x + (int)(time * 9.0f)) % 5 == 0 ? FROTH : FOAM, x, top + swell + 1, 1);
        if ((x * 7 + (int)(time * 14.0f)) % 23 < 6) {
            fill_square(renderer, SKIN, x, top + 4 + (x / 23) % 2 * 3, 1);
        }
        if (x % 3 == 0 && sinf((float)x * 0.7f + time * 3.1f) > 0.6f) {
            fill_square(renderer, FROTH, x, top + swell - 1, 1);
        }
    }
}

/* One bubble's life: it rises, swells, then bursts into a ring on the surface. */
static void bubble(SDL_Renderer *renderer, int x, int top, int bottom, float t)
{
    if (t < 0.75f) {
        const float up = t / 0.75f;
        const int y = bottom - (int)(up * (float)(bottom - top - 2));
        const int r = up < 0.5f ? 1 : 2;
        fill_row(renderer, x - r + 1, y - r, r * 2 - 1, FOAM);
        fill_row(renderer, x - r + 1, y + r, r * 2 - 1, k_water[2]);
        fill_square(renderer, SKIN, x - r, y, 1);
        fill_square(renderer, k_water[1], x + r, y, 1);
        fill_square(renderer, FROTH, x + r - 1, y - r + 1, 1);
    } else {
        const int r = 2 + (int)((t - 0.75f) * 18.0f);
        fill_square(renderer, FROTH, x - r, top - 1, 1);
        fill_square(renderer, FROTH, x + r, top - 1, 1);
        fill_square(renderer, FOAM, x - r / 2, top - 2 - (r < 4 ? 1 : 0), 1);
        fill_square(renderer, FOAM, x + r / 2, top - 2 - (r < 4 ? 1 : 0), 1);
    }
}

void draw_hot_pools(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time)
{
    for (int i = 0; i < MAX_HOT_POOLS; i++) {
        const Rect *pool = &game->hotsprings.pools.pools[i];
        if (pool->w <= 0.0f) {
            continue;
        }
        const int left = origin_x + to_pixel(pool->x);
        const int top = to_pixel(pool->y);
        const int width = to_pixel(pool->w);
        if (left > view_w || left + width < 0) {
            continue;
        }
        const int x0 = left < 0 ? 0 : left;
        const int x1 = left + width > view_w ? view_w : left + width;
        const int bottom = top + to_pixel(pool->h) > SCREEN_H ? SCREEN_H : top + to_pixel(pool->h);
        body(renderer, x0, x1, top, bottom, time);
        surface(renderer, x0, x1, top, time);
        const int count = width / 14 + 1;
        for (int k = 0; k < count; k++) {
            const uint32_t h = hash2(i, k, 0xb0bbu);
            bubble(renderer, left + 3 + (int)(h % (uint32_t)(width > 8 ? width - 6 : 2)), top, bottom, fmodf(time * (0.45f + (float)((h >> 8) % 40u) / 100.0f) + (float)((h >> 16) % 100u) / 100.0f, 1.0f));
        }
        for (int k = 0; k < width / 26 + 1; k++) {                       /* steam lifting off it: thin, so what stands over it still reads */
            const float t = fmodf(time * 0.22f + (float)k * 0.37f + (float)i * 0.19f, 1.0f);
            const int x = left + 8 + (k * 26 + (int)(hash2(k, i, 0x57eau) % 11u)) % (width > 10 ? width - 8 : 4) + (int)lroundf(sinf(t * 5.0f + (float)k) * 3.0f);
            hot_puff(renderer, x, top - 2 - (int)(t * 36.0f), 4.0f + t * 10.0f, 0.7f, 0.95f * (1.0f - t), &k_hot_scald, (uint32_t)(i * 7 + k));
        }
    }
}
