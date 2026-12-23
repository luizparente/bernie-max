/*
 * sprite_cemetery_tiles.[ch] - See sprite_cemetery_tiles.h. Cold moonlit ground: dead grass stiff with frost over dark earth full of roots and old bones.
 */
#include "render/sprite_cemetery_tiles.h"

#include "core/config.h"
#include "render/paint.h"

#define INK 0x100c18

static void earth(SDL_Surface *s, int tx, int ty, int look)
{
    for (int y = 0; y < TILE_SIZE; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            const uint32_t h = hash2(x + look * 17, y, 0x71u);
            uint32_t rgb = 0x2e2438;
            if (hash2((x + look * 5) / 3, y / 2, 0x33u) % 5u == 0u) {
                rgb = 0x3a2e44;                             /* clods */
            } else if (h % 13u == 0u) {
                rgb = 0x221a2c;
            } else if (h % 29u == 0u) {
                rgb = 0x54485e;                             /* a pale pebble */
            }
            paint_put(s, tx + x, ty + y, rgb, 255);
        }
    }
}

static void sides(SDL_Surface *s, int tx, int ty, int from, int edges)
{
    for (int y = from; y < TILE_SIZE; y++) {
        if (edges & TILE_EDGE_LEFT) {
            paint_put(s, tx, ty + y, INK, 255);
            paint_put(s, tx + 1, ty + y, 0x4c3c58, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + y, INK, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + y, 0x1c1626, 255);
        }
    }
}

static void paint_deep(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4, edges = arg % 4;
    earth(s, tx, ty, look + 3);
    if (look == 1) {                                        /* an old bone */
        static const char *const k_bone[4] = { "oo.....oo", "ooooooooo", "ooooooooo", "oo.....oo" };
        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 9; c++) {
                if (k_bone[r][c] == 'o') {
                    paint_put(s, tx + 3 + c, ty + 7 + r - c / 4, r < 2 ? 0x8e86a0 : 0x6a6280, 255);
                }
            }
        }
    }
    if (look == 2) {                                        /* a root */
        for (int x = 0; x < TILE_SIZE; x++) {
            paint_put(s, tx + x, ty + 5 + (int)(hash2(x / 3, 1, 0x19u) % 3u), 0x4a3430, 255);
        }
    }
    sides(s, tx, ty, 0, edges);
}

static void paint_ground(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4, edges = arg % 4;
    earth(s, tx, ty, look);
    for (int x = 0; x < TILE_SIZE; x++) {
        const uint32_t h = hash2(x + look * 31, 3, 0x55u);
        const int hang = 3 + (int)(h % 4u);                 /* tufts hang unevenly over the earth */
        for (int y = 0; y < hang; y++) {
            paint_put(s, tx + x, ty + y, y == 0 ? 0xdce8f4 : y == 1 ? 0x9cb4c4 : y == 2 ? 0x5c7468 : 0x3c5048, 255);
        }
        paint_put(s, tx + x, ty + hang, 0x1c2428, 255);
    }
    sides(s, tx, ty, 3, edges);
}

void cemetery_tile_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < CEMETERY_TILE_LOOKS * 4; i++) {
        sprite_define(defs, (SpriteId)(SPRITE_CEMETERY_GROUND_0 + i), TILE_SIZE, TILE_SIZE, paint_ground, i);
        sprite_define(defs, (SpriteId)(SPRITE_CEMETERY_DEEP_0 + i), TILE_SIZE, TILE_SIZE, paint_deep, i);
    }
}
