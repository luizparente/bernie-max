/*
 * draw_water.[ch] - The water under the lake's ice (see draw_water.h).
 */
#include "render/draw_water.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "world/game_water.h"

#define WATER_LEVELS 5

/* From the black depths to the lit crest. */
static const uint32_t k_water[WATER_LEVELS] = { 0x08193d, 0x0f3566, 0x17559a, 0x2a86cc, 0x7cd0f4 };
#define FOAM 0xf2fcff
#define CHUNKS_PER_HOLE_TILE 1

/* How bright the water is at pixel (x, y), `depth` px under its surface: 0 .. WATER_LEVELS - 1. */
static int shade(int x, int y, int depth, float time)
{
    const float surface = 1.0f - (float)depth / (float)(SCREEN_H - (int)WATER_SURFACE_Y);
    float v = 0.9f + 2.2f * surface * surface;
    v += 0.45f * sinf((float)x * 0.21f + time * 1.7f + sinf((float)y * 0.6f + time));
    v += 0.30f * sinf((float)x * 0.43f - time * 2.4f + (float)y * 0.3f);
    int level = dither_level(v, x, y);
    return level < 0 ? 0 : (level >= WATER_LEVELS ? WATER_LEVELS - 1 : level);
}

static int wave(int x, float time)
{
    return (int)floorf(1.3f * sinf((float)x * 0.17f + time * 2.0f) + 0.7f * sinf((float)x * 0.39f - time * 1.5f) + 0.5f);
}

static void draw_column_strip(SDL_Renderer *renderer, int x, int origin_x, float time)
{
    const int top = (int)WATER_SURFACE_Y + wave(x, time);
    int run_start = top;
    int run_level = shade(x, top, 0, time);
    for (int y = top + 1; y <= SCREEN_H; y++) {
        const int level = y < SCREEN_H ? shade(x, y, y - top, time) : -1;
        if (level == run_level) {
            continue;
        }
        const uint32_t rgb = k_water[run_level];
        SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb), 255);
        const SDL_Rect run = { origin_x + x, run_start, 1, y - run_start };
        SDL_RenderFillRect(renderer, &run);
        run_start = y;
        run_level = level;
    }
    /* The foam: a white rim, broken in a travelling pattern, over a lit crest. */
    fill_row(renderer, origin_x + x, top, 1, ((x + (int)(time * 6.0f)) % 5 < 3) ? FOAM : k_water[WATER_LEVELS - 1]);
    if ((hash2(x, (int)(time * 3.0f), 0xf0a4u) % 13u) == 0) {
        fill_square(renderer, FOAM, origin_x + x, top - 1, 1);                  /* a sparkle of spray */
    }
}

/* A chunk of ice bobbing on the water: a tilted white slab with a blue underside, drifting a little, on a beat of its own. */
static void draw_chunk(SDL_Renderer *renderer, int col, int slot, int origin_x, float time)
{
    const uint32_t h = hash2(col, slot, 0xc4a9u);
    const float phase = (float)(h & 255u) / 40.0f;
    const int x = origin_x + col * TILE_SIZE + 3 + (int)(h >> 8 & 7u) + (int)floorf(2.0f * sinf(time * 0.8f + phase) + 0.5f);
    const int y = (int)WATER_SURFACE_Y + wave(x - origin_x, time) - 1;
    const int w = 5 + (int)(h >> 12 & 3u);
    fill_row(renderer, x, y - 1, w - 1, 0xf2fcff);
    fill_row(renderer, x - 1, y, w + 1, 0xbfe6f7);
    fill_row(renderer, x, y + 1, w - 1, 0x6fb6e0);
    fill_square(renderer, 0xffffff, x + 1, y - 1, 1);
}

void draw_water(SDL_Renderer *renderer, const SpriteSheet *sheet, const TileMap *map, int origin_x, int view_w, float time)
{
    (void)sheet;
    int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE) - 1;
    int last = (int)floorf((float)(view_w - origin_x - 1) / (float)TILE_SIZE) + 1;
    first = first < 0 ? 0 : first;
    last = last >= map->cols ? map->cols - 1 : last;

    for (int col = first; col <= last; col++) {
        if (!water_in_column(map, col)) {
            continue;
        }
        for (int x = col * TILE_SIZE; x < (col + 1) * TILE_SIZE; x++) {
            draw_column_strip(renderer, x, origin_x, time);
        }
        for (int slot = 0; slot < CHUNKS_PER_HOLE_TILE; slot++) {
            if (hash2(col, slot, 0xc4a8u) % 2u == 0) {
                draw_chunk(renderer, col, slot, origin_x, time);
            }
        }
    }
}
