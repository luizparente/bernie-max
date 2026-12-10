/*
 * sprite_lake_tiles.[ch] - Glimmer Lake's tiles (see sprite_lake_tiles.h).
 */
#include "render/sprite_lake_tiles.h"

#include "core/config.h"
#include "render/paint.h"

#define ICE_RIM     0xeefaff    /* the lit top edge */
#define ICE_HI      0xc8ecfb
#define ICE_LIGHT   0x9fd8f2
#define ICE_MID     0x6cb7e3
#define ICE_DEEP    0x3f8bc4
#define ICE_DARK    0x2a62a0
#define ICE_SHADOW  0x1f4a85
#define ICE_GLINT   0xffffff
#define ICE_CYAN    0x8ff0ff
#define ROCK_LIT    0xc3d6f0
#define ROCK_MID    0x8aa3cd
#define ROCK_BASE   0x7189b8
#define ROCK_DARK   0x4d6397
#define ROCK_DEEP   0x2a3560
#define SNOW_CAP    0xf3f8ff
#define SNOW_SHADE  0xb9d0ee

static int hash_range(uint32_t hash, int low, int high)
{
    return low + (int)(hash % (uint32_t)(high - low + 1));
}

/* The ice's body colour at depth `py` of a tile (0 top .. 15 bottom): bands of light to deep, dithered where they meet. */
static uint32_t ice_band(int px, int py, bool top)
{
    static const uint32_t k_band[] = { ICE_HI, ICE_LIGHT, ICE_MID, ICE_DEEP, ICE_DARK };
    const float depth = (float)py / 15.0f * (top ? 3.0f : 2.0f) + (top ? 0.0f : 1.6f);
    int level = dither_banded(depth + 0.2f, px, py, 0.55f);
    level = level < 0 ? 0 : (level > 4 ? 4 : level);
    return k_band[level];
}

/* Streaks of brighter ice that run along the glass and a few sparkles, each look its own. */
static void paint_streaks(SDL_Surface *s, int tx, int ty, int look, bool top)
{
    for (int i = 0; i < 3; i++) {
        const uint32_t h = hash2(look, i, 0x1ce5u);
        const int x = hash_range(h, 1, 9);
        const int y = hash_range(h >> 8, top ? 4 : 1, 13);
        const int len = hash_range(h >> 16, 3, 6);
        for (int j = 0; j < len; j++) {
            paint_put(s, tx + x + j, ty + y + (j / 3), j == 0 ? ICE_HI : ICE_CYAN, 255);
        }
    }
    const uint32_t h = hash2(look, 9, 0x5a4cu);
    paint_put(s, tx + hash_range(h, 2, 13), ty + hash_range(h >> 8, 5, 12), ICE_GLINT, 255);
}

static void paint_edges(SDL_Surface *s, int tx, int ty, int edges)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        if (edges & TILE_EDGE_LEFT) {
            paint_put(s, tx, ty + py, ICE_SHADOW, 255);
            paint_put(s, tx + 1, ty + py, ICE_DARK, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, ICE_HI, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + py, ICE_LIGHT, 255);
        }
    }
}

/* The deep ice under the floor: darker, with a few white hairline fractures. arg = look * 4 + edge flags. */
static void paint_deep(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const bool speck = hash2(px, py, (uint32_t)look * 31u + 7u) % 23u == 0;
            paint_put(s, tx + px, ty + py, speck ? ICE_MID : (((px + py) & 1) && py > 5 ? ICE_DARK : ICE_DEEP), 255);
        }
    }
    const int x = hash_range(hash2(look, 4, 0xfa11u), 3, 11);
    for (int i = 0; i < 7; i++) {
        paint_put(s, tx + x + (i % 3 == 1 ? 1 : 0) - (i > 4 ? 1 : 0), ty + 2 + i * 2, ICE_LIGHT, 255);
        paint_put(s, tx + x + (i % 3 == 1 ? 1 : 0) - (i > 4 ? 1 : 0), ty + 3 + i * 2, ICE_MID, 255);
    }
    paint_edges(s, tx, ty, arg % 4);
}

/* The floor's surface: glass with a bright rim on top, a glossy band under it, streaks and sparkles. */
static void paint_ice(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_put(s, tx + px, ty + py, ice_band(px, py, true), 255);
        }
    }
    for (int px = 0; px < TILE_SIZE; px++) {
        paint_put(s, tx + px, ty, ICE_RIM, 255);
        paint_put(s, tx + px, ty + 1, (px + look) % 5 == 0 ? ICE_HI : ICE_LIGHT, 255);
    }
    paint_streaks(s, tx, ty, look, true);
    paint_edges(s, tx, ty, arg % 4);
    if (arg % 4 & TILE_EDGE_LEFT) {
        paint_put(s, tx, ty, 0, 0);
    }
    if (arg % 4 & TILE_EDGE_RIGHT) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
}

/* ---- Frozen rock ---------------------------------------------------------------------------------- */

/* One facet of crystal: pixels left of the diagonal x + y = c are lit, those right of it in shade. */
static uint32_t rock_pixel(int px, int py, int look)
{
    const int a = hash_range(hash2(look, 1, 0x70c4u), 5, 10);
    const int b = hash_range(hash2(look, 2, 0x70c4u), 14, 22);
    const int c = hash_range(hash2(look, 3, 0x70c4u), 2, 6);
    uint32_t rgb = ROCK_BASE;
    if (px + py < a) {
        rgb = ROCK_LIT;
    } else if (px + py > b) {
        rgb = ROCK_DARK;
    } else if (px - py > c + 4) {
        rgb = ROCK_MID;
    }
    if (hash2(px / 2, py / 2, (uint32_t)look * 13u + 5u) % 9u == 0) {
        rgb = rgb_mix(rgb, ROCK_DEEP, 90);
    }
    return rgb;
}

static void paint_rock_body(SDL_Surface *s, int tx, int ty, int look)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_put(s, tx + px, ty + py, rock_pixel(px, py, look), 255);
        }
    }
    /* A facet edge, lit: where one crystal face meets the next. */
    const int a = hash_range(hash2(look, 1, 0x70c4u), 5, 10);
    for (int py = 0; py < TILE_SIZE; py++) {
        const int px = a - py;
        if (px >= 0 && px < TILE_SIZE) {
            paint_put(s, tx + px, ty + py, ICE_CYAN, 255);
        }
    }
    /* Frost in the seams, and a glint. */
    const uint32_t h = hash2(look, 8, 0x91ceu);
    paint_put(s, tx + hash_range(h, 3, 12), ty + hash_range(h >> 8, 3, 12), ICE_GLINT, 255);
    for (int py = 0; py < TILE_SIZE; py++) {
        paint_put(s, tx + TILE_SIZE - 1, ty + py, ROCK_DEEP, 255);
    }
}

/* The rock's top row: the same, with a cap of snow along the top that hangs in drifts. */
static void paint_rock_top(SDL_Surface *s, int tx, int ty, int look)
{
    paint_rock_body(s, tx, ty, look);
    for (int px = 0; px < TILE_SIZE; px++) {
        const int depth = 3 + (int)(hash2(px, look, 0x5a0cu) % 3u);
        for (int py = 0; py < depth; py++) {
            paint_put(s, tx + px, ty + py, py == depth - 1 ? SNOW_SHADE : (py == 0 ? ICE_GLINT : SNOW_CAP), 255);
        }
    }
}

static void paint_rock_body_sprite(SDL_Surface *s, int tx, int ty, int look)
{
    paint_rock_body(s, tx, ty, look);
}

void lake_tiles_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < LAKE_ICE_LOOKS * 4; i++) {
        sprite_define(defs, SPRITE_LAKE_ICE_0 + i, TILE_SIZE, TILE_SIZE, paint_ice, i);
        sprite_define(defs, SPRITE_LAKE_DEEP_0 + i, TILE_SIZE, TILE_SIZE, paint_deep, i);
    }
    for (int i = 0; i < LAKE_ROCK_LOOKS; i++) {
        sprite_define(defs, SPRITE_LAKE_ROCK_TOP_0 + i, TILE_SIZE, TILE_SIZE, paint_rock_top, i);
        sprite_define(defs, SPRITE_LAKE_ROCK_0 + i, TILE_SIZE, TILE_SIZE, paint_rock_body_sprite, i);
    }
}
