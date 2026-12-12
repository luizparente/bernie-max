/*
 * draw_syrup.[ch] - The syrup in the village's pits (see draw_syrup.h).
 */
#include "render/draw_syrup.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "world/game_syrup.h"

#define SYRUP_LEVELS 5

/* From the dark of the depths to the lit crest: the colours of caramel, from burnt sugar to maple. */
static const uint32_t k_syrup[SYRUP_LEVELS] = { 0x2e1408, 0x5a2a0e, 0x8e4a12, 0xc67a1c, 0xf0b040 };
#define GLOSS 0xfff0b8

/* How bright the syrup is at pixel (x, y), `depth` px under its surface: 0 .. SYRUP_LEVELS - 1. Slow and thick: long waves, little of them. */
static int shade(int x, int y, int depth, float time)
{
    const float surface = 1.0f - (float)depth / (float)(SCREEN_H - (int)SYRUP_SURFACE_Y);
    float v = 0.7f + 2.4f * surface * surface;
    v += 0.40f * sinf((float)x * 0.12f + time * 0.9f + sinf((float)y * 0.5f + time * 0.6f));
    v += 0.22f * sinf((float)x * 0.31f - time * 1.3f + (float)y * 0.25f);
    const int level = dither_level(v, x, y);
    return level < 0 ? 0 : (level >= SYRUP_LEVELS ? SYRUP_LEVELS - 1 : level);
}

static int wave(int x, float time)
{
    return (int)floorf(1.2f * sinf((float)x * 0.11f + time * 1.1f) + 0.6f * sinf((float)x * 0.27f - time * 0.8f) + 0.5f);
}

static void draw_column_strip(SDL_Renderer *renderer, int x, int origin_x, float time)
{
    const int top = (int)SYRUP_SURFACE_Y + wave(x, time);
    int run_start = top;
    int run_level = shade(x, top, 0, time);
    for (int y = top + 1; y <= SCREEN_H; y++) {
        const int level = y < SCREEN_H ? shade(x, y, y - top, time) : -1;
        if (level == run_level) {
            continue;
        }
        const uint32_t rgb = k_syrup[run_level];
        SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb), 255);
        const SDL_Rect run = { origin_x + x, run_start, 1, y - run_start };
        SDL_RenderFillRect(renderer, &run);
        run_start = y;
        run_level = level;
    }
    /* The gloss: a light rim, broken in a slow travelling pattern, over the lit crest. */
    fill_row(renderer, origin_x + x, top, 1, ((x + (int)(time * 3.0f)) % 7 < 4) ? GLOSS : k_syrup[SYRUP_LEVELS - 1]);
}

/* A fat bubble that swells on the surface and holds there: a ring of gloss with a dark centre. */
static void draw_bubble(SDL_Renderer *renderer, int col, int origin_x, float time)
{
    const uint32_t h = hash2(col, 3, 0xb0b1u);
    const float phase = fmodf(time * 0.5f + (float)(h & 255u) / 255.0f, 1.0f);
    if (phase > 0.55f) {
        return;
    }
    const int x = origin_x + col * TILE_SIZE + 3 + (int)(h >> 8 & 7u);
    const int y = (int)SYRUP_SURFACE_Y + wave(x - origin_x, time) - 1;
    const int r = 1 + (int)(phase * 5.0f);
    fill_row(renderer, x - r + 1, y - r, 2 * r - 1, GLOSS);
    fill_row(renderer, x - r, y - r + 1, 2 * r + 1, k_syrup[3]);
    fill_square(renderer, GLOSS, x - r + 1, y - r + 1, 1);
}

void draw_syrup(SDL_Renderer *renderer, const SpriteSheet *sheet, const TileMap *map, int origin_x, int view_w, float time)
{
    (void)sheet;
    int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE) - 1;
    int last = (int)floorf((float)(view_w - origin_x - 1) / (float)TILE_SIZE) + 1;
    first = first < 0 ? 0 : first;
    last = last >= map->cols ? map->cols - 1 : last;

    for (int col = first; col <= last; col++) {
        if (!syrup_in_column(map, col)) {
            continue;
        }
        for (int x = col * TILE_SIZE; x < (col + 1) * TILE_SIZE; x++) {
            draw_column_strip(renderer, x, origin_x, time);
        }
        if (hash2(col, 1, 0xb0b0u) % 3u == 0) {
            draw_bubble(renderer, col, origin_x, time);
        }
    }
}
