/*
 * draw_lava.[ch] - The lava in the cave's pits.
 */
#include "render/draw_lava.h"

#include <math.h>

#include "core/config.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "world/game_lava.h"

#define LAVA_LEVELS 5

/* From the crust to the white-hot: what the lake is made of. */
static const uint32_t k_lava[LAVA_LEVELS] = { 0x4a0b08, 0x861a0c, 0xc8380e, 0xf27a18, 0xffd24a };

#define SMOKE_PER_TILE   2       /* puffs rising for every tile of lake */
#define SMOKE_RISE_PX    78.0f   /* how high one climbs before it is gone */
#define SMOKE_LIFT_TIME  5.0f    /* seconds it takes */
#define SMOKE_RGB        0x938782

/* How hot the lava is at pixel (x, y): 0 .. LAVA_LEVELS - 1, moving with the time. */
static int heat(int x, int y, int depth, float time)
{
    const float surface = 1.0f - (float)depth / (float)(SCREEN_H - (int)LAVA_SURFACE_Y);
    float v = 1.6f + 1.5f * surface;
    v += 0.55f * sinf((float)x * 0.11f + time * 1.3f + sinf((float)y * 0.45f + time * 0.7f));
    v += 0.40f * sinf((float)x * 0.27f - time * 2.1f + (float)y * 0.21f);
    int level = dither_level(v, x, y);
    /* Dark crust drifting over it in slabs. */
    if ((hash2((x + (int)(time * 7.0f)) / 11, y / 3, 0xc4a5u) % 14u) == 0) {
        level = 1;
    }
    return level < 0 ? 0 : (level >= LAVA_LEVELS ? LAVA_LEVELS - 1 : level);
}

/* The surface rides up and down a pixel or two, a wave moving along it. */
static int wave(int x, float time)
{
    return (int)floorf(1.4f * sinf((float)x * 0.13f + time * 2.2f) + 0.8f * sinf((float)x * 0.31f - time * 1.4f) + 0.5f);
}

static void draw_lake_columns(SDL_Renderer *renderer, int x0, int x1, int origin_x, float time)
{
    for (int x = x0; x < x1; x++) {
        const int top = (int)LAVA_SURFACE_Y + wave(x, time);
        int run_start = top;
        int run_level = heat(x, top, 0, time);
        for (int y = top + 1; y <= SCREEN_H; y++) {
            const int level = y < SCREEN_H ? heat(x, y, y - top, time) : -1;
            if (level == run_level) {
                continue;
            }
            const uint32_t rgb = k_lava[run_level];
            SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(rgb), (Uint8)rgb_g(rgb), (Uint8)rgb_b(rgb), 255);
            const SDL_Rect run = { origin_x + x, run_start, 1, y - run_start };
            SDL_RenderFillRect(renderer, &run);
            run_start = y;
            run_level = level;
        }
        /* The lit rim on top. */
        fill_row(renderer, origin_x + x, top, 1, k_lava[LAVA_LEVELS - 1]);
    }
}

/* A bubble swells on the surface, bursts into a ring of sparks, and is gone: on a beat of its own. */
static void draw_bubbles(SDL_Renderer *renderer, int col, int x0, int origin_x, float time)
{
    const uint32_t id = hash2(col, 3, 0xb0b1u);
    if (id % 3u != 0) {
        return;
    }
    const float beat = time * 0.9f + (float)(id >> 8 & 15u) * 0.37f;
    const float age = beat - floorf(beat);
    const int at = x0 + 3 + (int)((hash2(col, (int)floorf(beat), 0xb0b2u)) % 10u);
    const int top = (int)LAVA_SURFACE_Y + wave(at, time);
    if (age < 0.55f) {                                    /* swelling */
        const int r = 1 + (int)(age * 5.0f);
        fill_row(renderer, origin_x + at - r, top - r + 1, 2 * r + 1, k_lava[3]);
        fill_row(renderer, origin_x + at - r + 1, top - r, 2 * r - 1, k_lava[4]);
    } else if (age < 0.8f) {                              /* popped: sparks fly up and out */
        const float k = (age - 0.55f) / 0.25f;
        for (int i = -1; i <= 1; i += 2) {
            fill_square(renderer, k_lava[4], origin_x + at + i * (2 + (int)(k * 4.0f)), top - 2 - (int)(k * 5.0f), 1);
        }
        fill_square(renderer, k_lava[3], origin_x + at, top - 3 - (int)(k * 7.0f), 1);
    }
}

/* One puff of smoke: a disc with dithered edges, in one of three transparencies as it ages. */
static void draw_puff(SDL_Renderer *renderer, int cx, int cy, int radius, int alpha)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)rgb_r(SMOKE_RGB), (Uint8)rgb_g(SMOKE_RGB), (Uint8)rgb_b(SMOKE_RGB),
                           (Uint8)alpha);
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            const int d2 = dx * dx + dy * dy;
            if (d2 > radius * radius) {
                continue;
            }
            const int edge = d2 * 16 / (radius * radius + 1);          /* 0 in the middle .. 15 at the rim */
            if (bayer4(cx + dx, cy + dy) < 16 - edge) {
                const SDL_Rect dot = { cx + dx, cy + dy, 1, 1 };
                SDL_RenderFillRect(renderer, &dot);
            }
        }
    }
}

static void draw_smoke(SDL_Renderer *renderer, int col, int origin_x, float time)
{
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < SMOKE_PER_TILE; i++) {
        const uint32_t h = hash2(col, i, 0x5a0eu);
        const float age = fmodf(time / SMOKE_LIFT_TIME + (float)(h & 255u) / 255.0f, 1.0f);   /* 0 .. 1 over its life */
        const int x = origin_x + col * TILE_SIZE + (int)(h >> 8 & 15u) +
                      (int)floorf(3.0f * sinf(age * 7.0f + (float)(h >> 16 & 7u)) + 0.5f);
        const int y = (int)LAVA_SURFACE_Y - 2 - (int)(age * SMOKE_RISE_PX);
        const int radius = 3 + (int)(age * 6.0f);
        const int alpha = age < 0.34f ? 84 : (age < 0.67f ? 56 : 30);   /* three fixed transparencies: mild */
        draw_puff(renderer, x, y, radius, alpha);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void draw_lava(SDL_Renderer *renderer, const SpriteSheet *sheet, const TileMap *map, int origin_x, int view_w,
               float time)
{
    int first = (int)floorf((float)(-origin_x) / (float)TILE_SIZE) - 1;
    int last = (int)floorf((float)(view_w - origin_x - 1) / (float)TILE_SIZE) + 1;
    first = first < 0 ? 0 : first;
    last = last >= map->cols ? map->cols - 1 : last;

    for (int col = first; col <= last; col++) {
        if (!lava_in_column(map, col)) {
            continue;
        }
        draw_lake_columns(renderer, col * TILE_SIZE, (col + 1) * TILE_SIZE, origin_x, time);
        draw_bubbles(renderer, col, col * TILE_SIZE, origin_x, time);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    for (int col = first; col <= last; col++) {
        if (!lava_in_column(map, col)) {
            continue;
        }
        draw_smoke(renderer, col, origin_x, time);
        /* Its glow on the rock round it: only at every other tile, the lake being wide. */
        if (col % 2 == 0) {
            lighting_glow(renderer, &sheet->lighting, GLOW_LAVA, origin_x + col * TILE_SIZE + TILE_SIZE / 2,
                          (int)LAVA_SURFACE_Y - 4, (int)(100.0f + 24.0f * sinf(time * 1.1f + (float)col)));
        }
    }
}
