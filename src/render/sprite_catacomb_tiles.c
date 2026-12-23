/*
 * sprite_catacomb_tiles.[ch] - See sprite_catacomb_tiles.h. Warm old stone against the cold dark: the light is from the upper left.
 */
#include "render/sprite_catacomb_tiles.h"

#include "core/config.h"
#include "render/paint.h"

#define INK 0x140e1c

/* One stone of a course, `w` wide from `x0`: a lit top and left, a shaded foot, pits and the odd crack. */
static void stone(SDL_Surface *s, int tx, int ty, int x0, int y0, int w, int h, uint32_t salt)
{
    static const uint32_t k_face[3] = { 0x6a5466, 0x5e4b60, 0x735a68 };
    const uint32_t face = k_face[hash2(x0, y0, salt) % 3u];
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const int px = x0 + x, py = y0 + y;
            if (px < 0 || px >= TILE_SIZE || py >= TILE_SIZE) {
                continue;
            }
            uint32_t rgb = face;
            if (y == h - 1 || x == w - 1) {
                rgb = INK;                                  /* the mortar */
            } else if (y == 0 || x == 0) {
                rgb = 0x94788a;
            } else if (y == h - 2 || x == w - 2) {
                rgb = 0x443448;
            } else if (hash2(px, py, salt) % 11u == 0u) {
                rgb = 0x4c3b50;
            } else if (hash2(px, py, salt + 7u) % 23u == 0u) {
                rgb = 0x8a6e7e;
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
}

static void sides(SDL_Surface *s, int tx, int ty, int edges)
{
    for (int y = 0; y < TILE_SIZE; y++) {
        if (edges & TILE_EDGE_LEFT) {
            paint_put(s, tx, ty + y, INK, 255);
            paint_put(s, tx + 1, ty + y, 0x8a7084, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + y, INK, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + y, 0x382a40, 255);
        }
    }
}

/* Under the floor: courses of old brick, darker the deeper. */
static void paint_deep(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4, edges = arg % 4;
    stone(s, tx, ty, -3 - look, 0, 12, 8, 3u + (uint32_t)look);
    stone(s, tx, ty, 9 - look, 0, 11, 8, 11u + (uint32_t)look);
    stone(s, tx, ty, -8 + look, 8, 12, 8, 17u + (uint32_t)look);
    stone(s, tx, ty, 4 + look, 8, 14, 8, 23u + (uint32_t)look);
    for (int y = 0; y < TILE_SIZE; y++) {
        for (int x = 0; x < TILE_SIZE; x++) {
            paint_put(s, tx + x, ty + y, INK, 90);
        }
    }
    sides(s, tx, ty, edges);
}

/* The floor: big worn flags with a pale lip to walk on, and dust lying in the joints; one look has a little skull set into the stone. */
static void paint_floor(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4, edges = arg % 4;
    stone(s, tx, ty, -2 - look * 3, 0, 14, 9, 31u + (uint32_t)look);
    stone(s, tx, ty, 12 - look * 3, 0, 14, 9, 37u + (uint32_t)look);
    stone(s, tx, ty, -5, 9, 12, 7, 41u + (uint32_t)look);
    stone(s, tx, ty, 7, 9, 13, 7, 43u + (uint32_t)look);
    for (int x = 0; x < TILE_SIZE; x++) {
        paint_put(s, tx + x, ty, 0xc4a8ac, 255);
        paint_put(s, tx + x, ty + 1, hash2(x, look, 5u) % 3u == 0u ? 0x8a7084 : 0xa88c98, 255);
        if (hash2(x, look, 9u) % 4u == 0u) {
            paint_put(s, tx + x, ty + 2, 0xa88c98, 255);        /* dust fallen over the lip */
        }
    }
    if (look == 2) {
        static const char *const k_skull[6] = { ".oooo.", "oooooo", "o..o..", "oooooo", ".o.o..", ".oooo." };
        for (int r = 0; r < 6; r++) {
            for (int c = 0; c < 6; c++) {
                const bool bone = k_skull[r][c] == 'o';
                if (bone || (r > 1 && r < 4)) {
                    paint_put(s, tx + 5 + c, ty + 4 + r, bone ? 0x9c8890 : INK, 255);
                }
            }
        }
    }
    sides(s, tx, ty, edges);
}

void catacomb_tile_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < CATACOMB_TILE_LOOKS * 4; i++) {
        sprite_define(defs, (SpriteId)(SPRITE_CATACOMB_FLOOR_0 + i), TILE_SIZE, TILE_SIZE, paint_floor, i);
        sprite_define(defs, (SpriteId)(SPRITE_CATACOMB_DEEP_0 + i), TILE_SIZE, TILE_SIZE, paint_deep, i);
    }
}
