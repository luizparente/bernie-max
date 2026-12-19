/*
 * sprite_mine_tiles.c - Abandoned Mine's scaffold board, crumbling timber and ore chest (see sprite_mine_tiles.h).
 */
#include "render/sprite_mine_tiles.h"

#include "core/config.h"
#include "render/paint.h"

#define WOOD_RIM   0x8a6c42     /* the lit top edge: the light is from the upper right */
#define WOOD_LIT   0x6e5636
#define WOOD       0x544029
#define WOOD_DARK  0x3a2d1d
#define WOOD_INK   0x1c140d
#define IRON       0x56606e
#define IRON_DARK  0x353d49
#define IRON_INK   0x1b1f27
#define ROCK_LIT   0x4a5668
#define ROCK       0x2e3848
#define ROCK_DARK  0x1c232f
#define GOLD       0xd9b44a
#define GOLD_HOT   0xfbe08a
#define GOLD_DIM   0x8a6f2c

/* The scaffold board: a run of planks across the top (the platform), nailed down, over a beam with a brace. piece 0: the left end; 1: a stretch; 2: the right end. */
static void paint_plank(SDL_Surface *s, int tx, int ty, int piece)
{
    for (int px = 0; px < TILE_SIZE; px++) {
        const bool end = (piece == 0 && px == 0) || (piece == 2 && px == TILE_SIZE - 1);
        for (int k = 0; k < 6; k++) {
            uint32_t rgb = k == 0 ? WOOD_RIM : (k < 3 ? WOOD_LIT : (k < 5 ? WOOD : WOOD_DARK));
            if ((px + piece * 5) % 8 == 7 && k > 0 && k < 5) {
                rgb = WOOD_INK;                                       /* the joint between two boards */
            }
            if (k == 1 && (px + piece * 5) % 8 == 2) {
                rgb = IRON;                                           /* a nail */
            }
            if (end && k > 0) {
                rgb = WOOD_INK;
            }
            paint_put(s, tx + px, ty + 1 + k, rgb, 255);
        }
        paint_put(s, tx + px, ty + 7, WOOD_INK, 255);                  /* the underside's shadow line */
    }
    for (int px = 1; px < TILE_SIZE - 1; px++) {                       /* the beam under the boards */
        paint_put(s, tx + px, ty + 8, WOOD_DARK, 255);
        paint_put(s, tx + px, ty + 9, px % 6 == 0 ? WOOD_INK : WOOD, 255);
    }
    for (int k = 0; k < 5; k++) {                                      /* a brace: a diagonal strut at the end, a cross at the middle */
        const int bx = piece == 0 ? 1 + k : (piece == 2 ? TILE_SIZE - 2 - k : 3 + k);
        paint_put(s, tx + bx, ty + 10 + k, k == 0 ? WOOD_LIT : WOOD_DARK, 255);
        if (piece == 1) {
            paint_put(s, tx + TILE_SIZE - 4 - k, ty + 10 + k, WOOD_DARK, 255);
        }
    }
}

/* Crumbling timber: a face of upright rotten planks, split along the grain, splintered at the top and eaten away at the corners; two patterns. */
static void paint_timber(SDL_Surface *s, int tx, int ty, int look)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const int board = (px + look * 3) / 4;
            uint32_t rgb = py < 2 ? WOOD_RIM : (((px + look * 3) % 4 == 3) ? WOOD_INK : ((px + look * 3) % 4 == 2 ? WOOD_LIT : WOOD));
            if (hash2(board, py / 3, 0x71b3u + (uint32_t)look) % 9u == 0 && py > 1) {
                rgb = WOOD_DARK;                                       /* a patch of rot */
            }
            if (hash2(px, py, 0x5b17u + (uint32_t)look) % 41u == 0) {
                rgb = IRON;                                            /* a rusty nail head */
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    for (int px = 0; px < TILE_SIZE; px++) {                           /* splinters along the top */
        const int h = (int)(hash2(px, look, 0x5911u) % 3u);
        for (int k = 0; k < h; k++) {
            paint_put(s, tx + px, ty + k, 0, 0);
        }
    }
    for (int py = 5; py < TILE_SIZE; py++) {                           /* a long split down the face */
        paint_put(s, tx + 6 + look * 3 + (py / 4) % 2, ty + py, WOOD_INK, 255);
    }
}

/* The ore chest: a niche of cracked rock with an iron-banded chest in it, a seam of gold across it and a glint on its lid. */
static void paint_chest(SDL_Surface *s, int tx, int ty, int look)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            uint32_t rgb = px > 12 ? ROCK_LIT : (hash2(px, py, 0x3c33u) % 7u == 0 ? ROCK_DARK : ROCK);
            if (px == 0 || py == TILE_SIZE - 1) {
                rgb = ROCK_DARK;
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    for (int k = 0; k < TILE_SIZE; k++) {                              /* the gold seam: a hairline crack through the rock, brighter in places */
        const int y = (k * 5 / 3 + look * 4 + (k > 8 ? 2 : 0)) % TILE_SIZE;
        paint_put(s, tx + k, ty + y, k % 5 == 0 ? GOLD_HOT : (k % 3 == 0 ? GOLD : GOLD_DIM), 255);
    }
    for (int py = 5; py < 14; py++) {                                  /* the chest: a box with a rounded lid */
        for (int px = 3; px < 13; px++) {
            const bool lid = py < 8;
            uint32_t rgb = lid ? (py == 5 ? WOOD_RIM : WOOD_LIT) : WOOD;
            if (px == 3 || px == 12) {
                rgb = WOOD_INK;
            }
            if (px == 6 || px == 9) {
                rgb = py == 7 ? IRON_INK : IRON;                       /* the iron bands */
            }
            if (py == 13) {
                rgb = WOOD_DARK;
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    paint_put(s, tx + 7, ty + 9, GOLD_HOT, 255);                       /* the lock */
    paint_put(s, tx + 8, ty + 9, GOLD, 255);
    paint_put(s, tx + 8, ty + 6, 0xffffff, 255);                       /* a glint on the lid */
    paint_put(s, tx + 5 + look * 4, ty + 3, GOLD_HOT, 255);           /* a nugget in the rock above */
}

void mine_tiles_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < MINE_PLANK_PIECES; i++) {
        sprite_define(defs, SPRITE_MINE_PLANK_0 + i, TILE_SIZE, TILE_SIZE, paint_plank, i);
    }
    for (int i = 0; i < MINE_TIMBER_LOOKS; i++) {
        sprite_define(defs, SPRITE_MINE_TIMBER_0 + i, TILE_SIZE, TILE_SIZE, paint_timber, i);
    }
    for (int i = 0; i < MINE_CHEST_LOOKS; i++) {
        sprite_define(defs, SPRITE_MINE_CHEST_0 + i, TILE_SIZE, TILE_SIZE, paint_chest, i);
    }
}
