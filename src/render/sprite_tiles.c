/*
 * sprite_tiles.[ch] - Ground tiles: snow-capped top, frozen earth, stone and
 *   the ice-blue bricks.
 */
#include "render/sprite_tiles.h"

#include "core/config.h"
#include "render/paint.h"

#define SNOW_HI     0xfbfdff

#define SNOW_LIT    0xe2eefc

#define SNOW_MID    0xc2d5f3

#define SNOW_SHADE  0x9bb3e2

#define SNOW_DEEP   0x7488c4

#define EARTH_LIGHT 0x7d5642

#define EARTH_BASE  0x64443b

#define EARTH_MID   0x4f3637

#define EARTH_DARK  0x3a2a31

#define EARTH_FROST 0xa9c3ea

#define STONE_LIGHT 0x9d96b0

#define STONE_DARK  0x625c7e

#define OVERHANG_SHADOW 0x1f1f4a

static int hash_range(uint32_t hash, int low, int high)
{
    return low + (int)(hash % (uint32_t)(high - low + 1));
}

#define TILE_EDGE_LEFT_BIT  1

#define TILE_EDGE_RIGHT_BIT 2

static void paint_earth_pixel(SDL_Surface *s, int tx, int ty, int px, int py,
                              int variant)
{
    const uint32_t salt = (uint32_t)variant * 977u + 5u;
    const uint32_t n = hash2(px / 2, py, salt) >> 8;
    uint32_t rgb = EARTH_BASE;
    switch (n % 11u) {
    case 0: case 1: rgb = EARTH_DARK; break;
    case 2: rgb = EARTH_MID; break;
    case 3: case 4: rgb = EARTH_LIGHT; break;
    default: break;
    }
    paint_put(s, tx + px, ty + py, rgb, 255);
}

/* A small stone: a lit top row over a shaded bottom row, with a dark rim. */
static void paint_stone(SDL_Surface *s, int x, int y)
{
    paint_rect(s, x, y, 3, 1, STONE_LIGHT, 255);
    paint_rect(s, x, y + 1, 3, 1, STONE_DARK, 255);
    paint_put(s, x + 1, y, 0xd4cfe6, 255);
}

static void paint_earth(SDL_Surface *s, int tx, int ty, int arg)
{
    const int variant = arg / 4;
    const int edges = arg % 4;

    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_earth_pixel(s, tx, ty, px, py, variant);
        }
    }

    const uint32_t h = hash2(variant, 31, 0xe47u);
    paint_stone(s, tx + hash_range(h, 1, 10), ty + hash_range(h >> 8, 7, 12));
    if (variant & 1) {
        paint_stone(s, tx + hash_range(h >> 4, 2, 12),
                    ty + hash_range(h >> 12, 12, 14));
    }
    for (int i = 0; i < 3; i++) {   /* frost glinting in the soil */
        const uint32_t f = hash2(variant, i, 0xf20u);
        paint_put(s, tx + hash_range(f, 0, 15), ty + hash_range(f >> 8, 6, 15),
                  EARTH_FROST, 255);
    }
    if (variant & 2) {              /* a dark root crack */
        const int cx = hash_range(h >> 16, 3, 9);
        paint_put(s, tx + cx, ty + 9, EARTH_DARK, 255);
        paint_put(s, tx + cx + 1, ty + 10, EARTH_DARK, 255);
        paint_put(s, tx + cx + 1, ty + 11, EARTH_DARK, 255);
        paint_put(s, tx + cx + 2, ty + 12, EARTH_DARK, 255);
    }

    /* Walls: the face toward the moon (right) catches light; the one away
     * from it sinks into shadow. */
    for (int py = 0; py < TILE_SIZE; py++) {
        if (edges & TILE_EDGE_LEFT_BIT) {
            paint_put(s, tx, ty + py, 0x2a1f2e, 255);
            paint_put(s, tx + 1, ty + py, EARTH_DARK, 255);
        }
        if (edges & TILE_EDGE_RIGHT_BIT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, 0x8f6a58, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + py, EARTH_LIGHT, 255);
        }
    }
}

/*
 * Snow cap. Each column's depth wobbles from a hash, with the occasional drip
 * hanging below; the snow is lit on top, shaded underneath, and throws a
 * violet shadow on the earth below. Open ends are rounded off so a ledge of
 * snow looks like a soft drift, not a cut slab.
 */
static void paint_snow_top(SDL_Surface *s, int tx, int ty, int arg)
{
    const int variant = arg / 4;
    const int edges = arg % 4;
    int depth[TILE_SIZE];
    bool drip[TILE_SIZE];

    paint_earth(s, tx, ty, arg);

    for (int x = 0; x < TILE_SIZE; x++) {
        const uint32_t h = hash2(x, variant, 0x5a0u);
        depth[x] = 5 + (int)(h % 3u);
        drip[x] = (h >> 12) % 5u == 0 && x > 1 && x < TILE_SIZE - 2;
    }
    /* Smooth the profile so the lip does not look like a barcode. */
    for (int x = 1; x < TILE_SIZE - 1; x++) {
        if (depth[x] - depth[x - 1] > 1) {
            depth[x] = depth[x - 1] + 1;
        }
    }

    for (int x = 0; x < TILE_SIZE; x++) {
        const int d = depth[x];
        for (int y = 0; y < d + 1; y++) {       /* shadow on the soil */
            if (y == d) {
                uint32_t rgb;
                int a;
                if (paint_get(s, tx + x, ty + y, &rgb, &a)) {
                    paint_put(s, tx + x, ty + y,
                              rgb_mix(rgb, OVERHANG_SHADOW, 150), 255);
                }
            }
        }
        for (int y = 0; y < d; y++) {
            uint32_t rgb = SNOW_LIT;
            if (y == 0) {
                rgb = SNOW_HI;
            } else if (y >= d - 1) {
                rgb = SNOW_SHADE;
            } else if (y >= d - 2) {
                rgb = SNOW_MID;
            } else if ((hash2(x, y, (uint32_t)variant + 77u) >> 9) % 7u == 0) {
                rgb = SNOW_HI;
            }
            paint_put(s, tx + x, ty + y, rgb, 255);
        }
        if (drip[x]) {                          /* a hanging blob of snow */
            paint_put(s, tx + x, ty + d, SNOW_SHADE, 255);
            paint_put(s, tx + x, ty + d + 1, SNOW_DEEP, 255);
        }
    }

    /* Rounded ends: erase the very corner and cap the next pixel in shade. */
    for (int side = 0; side < 2; side++) {
        const bool open = (edges & (side == 0 ? TILE_EDGE_LEFT_BIT
                                              : TILE_EDGE_RIGHT_BIT)) != 0;
        if (!open) {
            continue;
        }
        const int sx = side == 0 ? 0 : TILE_SIZE - 1;
        const int in = side == 0 ? 1 : -1;
        paint_put(s, tx + sx, ty, 0, 0);
        paint_put(s, tx + sx + in, ty, SNOW_LIT, 255);
        paint_put(s, tx + sx, ty + 1, side == 0 ? SNOW_SHADE : SNOW_HI, 255);
        for (int y = 1; y < depth[sx]; y++) {
            paint_put(s, tx + sx, ty + y, side == 0 ? SNOW_SHADE : SNOW_LIT,
                      255);
        }
        paint_put(s, tx + sx, ty, 0, 0);
    }
}

#define ICE_MORTAR      0x34447f

#define ICE_MORTAR_DARK 0x28356a

#define ICE_TOP         0xd4e6fb

#define ICE_LEFT        0xbad2f2

#define ICE_BASE_HI     0x9dbbe3

#define ICE_BASE_LO     0x89a8d8

#define ICE_RIGHT       0x7b9ad0

#define ICE_BOTTOM      0x6a8cc4

#define ICE_GLOSS       0xbdd4f0

/* Where in the brick pattern a pixel lies: false on mortar. */
static bool brick_cell(int x, int y, int *x0, int *x1, int *y0, int *y1)
{
    if (y == 0 || y == 7 || y >= 14) {
        return false;
    }
    if (y < 7) {
        if (x == 7 || x == 15) {
            return false;
        }
        *x0 = x < 7 ? 0 : 8;
        *x1 = x < 7 ? 6 : 14;
        *y0 = 1;
        *y1 = 6;
        return true;
    }
    if (x == 3 || x == 11) {
        return false;
    }
    *x0 = x < 3 ? 0 : (x < 11 ? 4 : 12);
    *x1 = x < 3 ? 2 : (x < 11 ? 10 : 15);
    *y0 = 8;
    *y1 = 13;
    return true;
}

/* arg: bit 0 = variant, bit 1 = snow on top, bit 2 = icicles underneath. */
static void paint_brick(SDL_Surface *s, int tx, int ty, int arg)
{
    const int variant = arg & 1;
    const bool snow = (arg & 2) != 0;
    const bool icicles = (arg & 4) != 0;

    for (int y = 0; y < TILE_SIZE; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            int x0 = 0;
            int x1 = 0;
            int y0 = 0;
            int y1 = 0;
            uint32_t rgb;
            if (!brick_cell(x, y, &x0, &x1, &y0, &y1)) {
                rgb = y == 15 ? ICE_MORTAR_DARK : ICE_MORTAR;
            } else if (y == y0) {
                rgb = ICE_TOP;
            } else if (x == x0) {
                rgb = ICE_LEFT;
            } else if (y == y1) {
                rgb = ICE_BOTTOM;
            } else if (x == x1) {
                rgb = ICE_RIGHT;
            } else {
                rgb = (y - y0) * 2 < (y1 - y0) ? ICE_BASE_HI : ICE_BASE_LO;
                if ((x - y + variant * 5 + 22) % 11 == 0) {
                    rgb = ICE_GLOSS;            /* glassy diagonal sheen */
                }
            }
            paint_put(s, tx + x, ty + y, rgb, 255);
        }
    }

    if (icicles) {
        static const int k_spikes[2][3] = { { 2, 7, 12 }, { 4, 9, 13 } };
        for (int i = 0; i < 3; i++) {
            const int x = k_spikes[variant][i];
            paint_rect(s, tx + x, ty + 11, 2, 2, SNOW_LIT, 255);
            paint_put(s, tx + x, ty + 13, SNOW_MID, 255);
            paint_put(s, tx + x, ty + 14, SNOW_DEEP, 255);
            paint_put(s, tx + x + 1, ty + 11, SNOW_HI, 255);
        }
    }

    if (snow) {
        for (int x = 0; x < TILE_SIZE; x++) {
            const int d = 3 + (int)(hash2(x, variant, 0xb71u) % 2u);
            for (int y = 0; y < d; y++) {
                paint_put(s, tx + x, ty + y,
                          y == 0 ? SNOW_HI : (y == d - 1 ? SNOW_SHADE
                                                         : SNOW_LIT), 255);
            }
            uint32_t rgb;
            int a;
            if (paint_get(s, tx + x, ty + d, &rgb, &a)) {
                paint_put(s, tx + x, ty + d, rgb_mix(rgb, OVERHANG_SHADOW, 110),
                          255);
            }
        }
        paint_put(s, tx, ty, 0, 0);
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
}

void tiles_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < GROUND_VARIANTS * 4; i++) {
        sprite_define(defs, SPRITE_TILE_SNOW_0 + i, TILE_SIZE, TILE_SIZE,
                      paint_snow_top, i);
        sprite_define(defs, SPRITE_TILE_EARTH_0 + i, TILE_SIZE, TILE_SIZE,
                      paint_earth, i);
    }
    for (int i = 0; i < BRICK_VARIANTS * 4; i++) {
        sprite_define(defs, SPRITE_TILE_BRICK_0 + i, TILE_SIZE, TILE_SIZE,
                      paint_brick, i);
    }
}
