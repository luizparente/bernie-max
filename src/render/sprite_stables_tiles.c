/*
 * sprite_stables_tiles.[ch] - Reindeer Stables' tiles (see sprite_stables_tiles.h).
 */
#include "render/sprite_stables_tiles.h"

#include "core/config.h"
#include "presentation/tilestyle.h"
#include "render/backdrop_stables_parts.h"
#include "render/paint.h"

#define INK        0x1c0e0a     /* the ink round everything: a warm near-black brown */
#define TIMBER_DEEP 0x2c1a12
#define TIMBER_DARK 0x432a1c
#define TIMBER     0x62432a
#define TIMBER_LIT 0x87623c
#define TIMBER_HI  0xb08a52
#define HAY_DARK   0x9a6a1c
#define HAY        0xd49a2c
#define HAY_LIT    0xf0c458
#define HAY_HI     0xffe69a
#define TWINE      0x6a4a22
#define TWINE_LIT  0x9a7a40
#define BARN_RED   0x8a2a22
#define IRON       0x45454f
#define IRON_LIT   0x6e7080

/* Planks laid lengthways, five pixels a board, a butt joint here and there, the grain in short dark streaks, a nail at each end of a board. */
static uint32_t plank_pixel(int px, int py, int look, bool deep)
{
    const int row = (py + look * 2) % 5;
    const int board = (py + look * 2) / 5;
    const uint32_t joint = hash2(board, look, 0x57a1u);
    const bool seam_col = joint % 3u == 0 && px == 3 + (int)(joint >> 8) % 10;
    if (row == 4 || seam_col) {
        return deep ? TIMBER_DEEP : TIMBER_DARK;
    }
    uint32_t rgb = deep ? TIMBER_DARK : TIMBER;
    if (row == 0 && !deep) {
        rgb = TIMBER_LIT;                                       /* the top edge of each board catches the lantern */
    }
    const uint32_t h = hash2(px / 3, py, (uint32_t)look * 11u + 0x2b6du);
    if (h % 5u == 0) {
        rgb = deep ? TIMBER_DEEP : TIMBER_DARK;
    } else if (h % 17u == 0 && !deep) {
        rgb = TIMBER_LIT;
    }
    if (!seam_col && row == 2 && (px == 1 || px == 14) && !deep) {
        rgb = IRON;                                             /* a nail head at each end */
    }
    return rgb;
}

static void paint_planks(SDL_Surface *s, int tx, int ty, int look, bool deep, int edges)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_put(s, tx + px, ty + py, plank_pixel(px, py, look, deep), 255);
        }
        if (edges & TILE_EDGE_LEFT) {
            paint_put(s, tx, ty + py, INK, 255);
            paint_put(s, tx + 1, ty + py, TIMBER_DEEP, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, INK, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + py, deep ? TIMBER : TIMBER_HI, 255);
        }
    }
}

/* The floor: planks with straw trodden on top (the top two or three rows a ragged gold, a few strands standing up, a hoofprint pressed into one look). arg = look * 4 + edge flags. */
static void paint_floor(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4;
    paint_planks(s, tx, ty, look, false, arg % 4);
    for (int px = 0; px < TILE_SIZE; px++) {
        const uint32_t h = hash2(px, look, 0x7c31u);
        const int depth = 2 + (int)(h % 2u);                    /* the straw lies a little uneven */
        for (int py = 0; py < depth; py++) {
            paint_put(s, tx + px, ty + py, py == 0 ? (px > 7 ? HAY_HI : HAY_LIT) : (py == depth - 1 ? HAY_DARK : HAY), 255);
        }
        if (h % 6u == 0) {                                      /* a strand standing up */
            paint_put(s, tx + px, ty - 0, HAY_HI, 255);
            paint_put(s, tx + px, ty + depth, HAY_DARK, 255);
        }
    }
    if (look == 2) {                                            /* a hoofprint pressed through the straw: a dark crescent */
        paint_put(s, tx + 5, ty + 3, TIMBER_DEEP, 255);
        paint_put(s, tx + 6, ty + 4, TIMBER_DEEP, 255);
        paint_put(s, tx + 9, ty + 3, TIMBER_DEEP, 255);
        paint_put(s, tx + 8, ty + 4, TIMBER_DEEP, 255);
    }
    if ((arg % 4) & TILE_EDGE_LEFT) {
        paint_put(s, tx, ty, 0, 0);                             /* the straw is rounded off at a plank's end */
    }
    if ((arg % 4) & TILE_EDGE_RIGHT) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
}

/* The timber under the floor: dark boards, an iron strap across one look, a knot-hole in another. arg = look * 4 + edge flags. */
static void paint_deep(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4;
    paint_planks(s, tx, ty, look, true, arg % 4);
    if (look == 1) {
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_put(s, tx + px, ty + 6, IRON, 255);
            paint_put(s, tx + px, ty + 7, px % 5 == 2 ? IRON_LIT : IRON, 255);
            paint_put(s, tx + px, ty + 8, INK, 255);
        }
    }
    if (look == 2) {
        paint_put(s, tx + 9, ty + 7, INK, 255);                 /* a knot-hole */
        paint_put(s, tx + 10, ty + 7, TIMBER_DEEP, 255);
        paint_put(s, tx + 9, ty + 8, TIMBER_DEEP, 255);
    }
}

/* A bale of hay, bound with two strings: golden straw in rough lengthways strands, a darker shade low on the bale, the lit top and right edge, twine at a third and two thirds. arg = look * 2 + 1 when open above. */
static void paint_bale(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 2;
    const bool open_above = arg % 2 == 1;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const uint32_t h = hash2(px / 2, py, (uint32_t)look * 7u + 0x61a9u);
            uint32_t rgb = py < 4 ? HAY_LIT : (py < 11 ? HAY : HAY_DARK);
            if (h % 4u == 0) {
                rgb = py < 8 ? HAY_HI : HAY_DARK;               /* strands catching the light, strands in shadow */
            }
            if (px == 14 && py > 1) {
                rgb = HAY_LIT;                                  /* the lit right edge */
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    const int s1 = 4 + look;
    const int s2 = 11 + look;
    for (int py = 0; py < TILE_SIZE; py++) {
        paint_put(s, tx + s1, ty + py, py % 4 == 1 ? TWINE_LIT : TWINE, 255);
        paint_put(s, tx + s2, ty + py, py % 4 == 1 ? TWINE_LIT : TWINE, 255);
    }
    for (int px = 0; px < TILE_SIZE; px++) {
        paint_put(s, tx + px, ty + TILE_SIZE - 1, INK, 255);
        if (open_above) {
            paint_put(s, tx + px, ty, px > 8 ? HAY_HI : HAY_LIT, 255);
        }
    }
    for (int py = 0; py < TILE_SIZE; py++) {
        paint_put(s, tx, ty + py, INK, 255);
        paint_put(s, tx + TILE_SIZE - 1, ty + py, INK, 255);
    }
    paint_put(s, tx + 7, ty + 8 - look, BARN_RED, 255);          /* a scrap of red ribbon caught in the twine */
}

/* A loft board: a thick plank with its ends sawn, a lantern-lit top edge, a shadow under it. arg: 0 left end, 1 middle, 2 right end. */
static void paint_board(SDL_Surface *s, int tx, int ty, int arg)
{
    for (int py = 0; py < 6; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            uint32_t rgb = py == 0 ? TIMBER_HI : (py < 3 ? TIMBER_LIT : (py < 5 ? TIMBER : TIMBER_DARK));
            if (hash2(px / 2, py, (uint32_t)arg + 0x3a7du) % 6u == 0) {
                rgb = py < 3 ? TIMBER : TIMBER_DARK;
            }
            if ((arg == 0 && px == 0) || (arg == 2 && px == TILE_SIZE - 1) || py == 5) {
                rgb = INK;
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    paint_put(s, tx + 3, ty + 2, IRON, 255);                    /* a nail at each end */
    paint_put(s, tx + 12, ty + 2, IRON, 255);
    for (int px = 1; px < TILE_SIZE - 1; px++) {
        paint_put(s, tx + px, ty + 6, px % 2 ? 0x28160e : 0, px % 2 ? 90 : 0);      /* the shadow under it */
    }
}

/* The lamp post that stands in the foreground, over Bernie, on the floor (the user, 2026-12-20): painted by the backdrop's own painter straight into the atlas (a spot inside the sheet, so nothing wraps). */
static void paint_lamp(SDL_Surface *s, int tx, int ty, int arg)
{
    (void)arg;
    stables_paint_lamp_post(s, tx + STABLES_LAMP_POST_X, ty + STABLES_LAMP_GROUND, STABLES_LAMP_TALL);
}

void stables_tiles_sprites_define(SpriteDef *defs)
{
    sprite_define(defs, SPRITE_STABLES_LAMP, STABLES_LAMP_W, STABLES_LAMP_H, paint_lamp, 0);
    for (int i = 0; i < STABLES_FLOOR_LOOKS * 4; i++) {
        sprite_define(defs, SPRITE_STABLES_FLOOR_0 + i, TILE_SIZE, TILE_SIZE, paint_floor, i);
        sprite_define(defs, SPRITE_STABLES_DEEP_0 + i, TILE_SIZE, TILE_SIZE, paint_deep, i);
    }
    for (int i = 0; i < STABLES_BALE_LOOKS * 2; i++) {
        sprite_define(defs, SPRITE_STABLES_BALE_0 + i, TILE_SIZE, TILE_SIZE, paint_bale, i);
    }
    for (int i = 0; i < STABLES_BOARD_PIECES; i++) {
        sprite_define(defs, SPRITE_STABLES_BOARD_0 + i, TILE_SIZE, TILE_SIZE, paint_board, i);
    }
}
