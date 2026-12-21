/*
 * sprite_fort_tiles.c - The Snow Fort's tiles (see sprite_fort_tiles.h).
 */
#include "render/sprite_fort_tiles.h"

#include "core/config.h"
#include "presentation/tilestyle.h"
#include "render/paint.h"

#define INK        0x161432     /* the ink round everything: a deep violet-navy */
#define SNOW_HI    0xfaf6ff
#define SNOW       0xe4eafa
#define SNOW_SH    0xb8c4e6     /* snow in shadow: cool, a little violet */
#define SNOW_DEEP  0x8c98c8
#define BRICK_HI   0xd8e4f4
#define BRICK_LIT  0xbccade
#define BRICK      0x98a8c8
#define BRICK_SH   0x7684ac
#define BRICK_DEEP 0x56628c
#define MORTAR     0x434d7c
#define STEEL_LT   0xa6b2cc
#define STEEL      0x707c9c
#define STEEL_DK   0x3a4264
#define ICE_HI     0xf0fcff
#define ICE_LIT    0xc0e6f6
#define ICE        0x86bde2
#define ICE_DEEP   0x5088bc
#define ICE_DARK   0x34588c
#define ROSE       0xd8a0c0     /* the twilight caught on a lit face */
#define GOLD       0xf4c658
#define RIVET      0xdcc888

/* ---- Snow brick: courses of bricks with a stagger, lit on the right and on top ------------------------------------ */

/* The brick tone at (px, py): courses five rows tall, a brick eight wide, every other course shifted by half a brick; each brick a little lighter or darker than its neighbour. */
static uint32_t brick_pixel(int px, int py, int look, bool deep)
{
    const int course = (py + look * 2) / 5;
    const int row = (py + look * 2) % 5;
    const int shift = course % 2 == 0 ? 0 : 4;
    const int across = (px + shift) % 8;
    const int index = (px + shift) / 8;
    if (row == 4 || across == 7) {
        return MORTAR;
    }
    const uint32_t h = hash2(index, course, (uint32_t)look * 31u + 0x6f31u);
    uint32_t rgb = deep ? BRICK_SH : BRICK;
    if (h % 4u == 0) {
        rgb = deep ? BRICK_DEEP : BRICK_SH;                     /* a darker brick */
    } else if (h % 7u == 0) {
        rgb = deep ? BRICK : BRICK_LIT;                         /* a lighter one */
    }
    if (row == 0) {
        rgb = deep ? BRICK : BRICK_LIT;                         /* the top of each brick catches the light */
    }
    if (across == 6) {
        rgb = rgb_mix(rgb, BRICK_HI, deep ? 18 : 35);           /* ...and its right edge */
    }
    if (across == 0 && !deep) {
        rgb = rgb_mix(rgb, BRICK_DEEP, 35);                     /* the left edge is in shadow */
    }
    return rgb;
}

static void paint_bricks(SDL_Surface *s, int tx, int ty, int look, bool deep, int edges)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_put(s, tx + px, ty + py, brick_pixel(px, py, look, deep), 255);
        }
    }
    for (int py = 0; py < TILE_SIZE; py++) {
        if (edges & TILE_EDGE_LEFT) {
            paint_put(s, tx, ty + py, INK, 255);
            paint_put(s, tx + 1, ty + py, BRICK_DEEP, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, INK, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + py, deep ? BRICK_LIT : BRICK_HI, 255);
        }
    }
    if (deep) {                                                 /* frost creeping in the corners of the masonry, and now and then a rose-tinted fleck of twilight */
        for (int k = 0; k < 4; k++) {
            paint_put(s, tx + 2 + (k * 5 + look * 3) % 12, ty + 3 + (k * 7) % 11, k == 3 ? ROSE : SNOW_SH, 255);
        }
    }
}

/* The walkway: the same bricks under a cap of packed snow three rows deep (white on top, a violet shadow under it, a few drips down the faces), glints. arg = look * 4 + edge flags. */
static void paint_top(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4;
    const int edges = arg % 4;
    paint_bricks(s, tx, ty, look, false, edges);
    for (int px = 0; px < TILE_SIZE; px++) {
        const uint32_t h = hash2(px, look, 0x4a17u);
        const int cap = 3 + (int)(h % 2u);                      /* the cap is a little uneven */
        for (int py = 0; py < cap; py++) {
            const uint32_t rgb = py == 0 ? (px > 7 ? SNOW_HI : SNOW) : (py == cap - 1 ? SNOW_SH : SNOW);
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
        if (h % 6u == 0) {                                      /* a drip of snow down a brick face */
            paint_put(s, tx + px, ty + cap, SNOW_SH, 255);
            paint_put(s, tx + px, ty + cap + 1, SNOW_DEEP, 255);
        }
    }
    paint_put(s, tx + 3 + look * 4, ty, 0xffffff, 255);         /* a glint */
    paint_put(s, tx + 4 + look * 4, ty + 1, 0xffffff, 255);
    if (edges & TILE_EDGE_LEFT) {
        paint_put(s, tx, ty, 0, 0);                             /* the cap rounds off at the end of a wall */
    }
    if (edges & TILE_EDGE_RIGHT) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
}

/* The wall inside: bare bricks in shade, with frost in the corners. arg = look * 4 + edge flags. */
static void paint_wall(SDL_Surface *s, int tx, int ty, int arg)
{
    paint_bricks(s, tx, ty, arg / 4, true, arg % 4);
}

/* The ice-glazed rampart: a glaze of clear blue ice over the bricks, three rows deep and slick: pale on its lit edge, deep under it, with a long white streak of light. arg = look * 4 + edge flags. */
static void paint_glaze(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4;
    const int edges = arg % 4;
    paint_bricks(s, tx, ty, look, false, edges);
    for (int px = 0; px < TILE_SIZE; px++) {
        const uint32_t h = hash2(px, look, 0x91c3u);
        const int glaze = 3 + (int)(h % 2u);
        for (int py = 0; py < glaze; py++) {
            const uint32_t rgb = py == 0 ? (px > 8 ? ICE_HI : ICE_LIT) : (py == glaze - 1 ? ICE_DEEP : ICE);
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
        if (h % 7u == 0) {
            paint_put(s, tx + px, ty + glaze, ICE_DEEP, 255);
            paint_put(s, tx + px, ty + glaze + 1, ICE_DARK, 255);
        }
    }
    for (int px = 2 + look * 3; px < 8 + look * 3 && px < TILE_SIZE - 1; px++) {
        paint_put(s, tx + px, ty + 1, ICE_HI, 255);             /* the streak of light along the glaze */
    }
    if (edges & TILE_EDGE_LEFT) {
        paint_put(s, tx, ty, 0, 0);
    }
    if (edges & TILE_EDGE_RIGHT) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
}

/* ---- Ice-block masonry: the barricades, merlons and the roof of the maze --------------------------------------------- */

/* A block of faceted ice, 8 x 8 blocks in two courses, each a lit face and a shaded one with a diagonal gleam: arg = look * 2 + (open above: the top course carries a cap of snow). */
static void paint_block(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 2;
    const bool open_above = arg % 2 != 0;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const int bx = (px + (py / 8 == 0 ? 0 : 4) + look * 2) % 8;
            const int by = py % 8;
            uint32_t rgb = ICE;
            if (bx == 7 || by == 7) {
                rgb = ICE_DARK;                                 // the seam between two blocks
            } else if (by == 0 || bx == 6) {
                rgb = bx == 6 ? ICE_HI : ICE_LIT;               // lit on top and on the right
            } else if (bx == 0 || by == 6) {
                rgb = ICE_DEEP;                                 // shaded on the left and under
            } else if (bx + by == 8 || bx + by == 9) {
                rgb = bx + by == 8 ? ICE_HI : ICE_LIT;          // the diagonal gleam
            } else if ((bx + by) % 5 == 0) {
                rgb = rgb_mix(ICE, ROSE, 28);                   // the twilight caught inside the ice
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    if (open_above) {                                           /* the crenel: a cap of snow on the top, with the merlon's lit corner */
        for (int px = 0; px < TILE_SIZE; px++) {
            const int cap = 2 + (int)(hash2(px, look, 0x2b19u) % 2u);
            for (int py = 0; py < cap; py++) {
                paint_put(s, tx + px, ty + py, py == 0 ? SNOW_HI : (py == cap - 1 ? SNOW_SH : SNOW), 255);
            }
        }
    }
}

/* A cracked snow-brick wall: bricks gone pale and loose, a black zig-zag crack through them, chipped corners: it is plainly breakable, and nothing but the shield's dash breaks it. arg = look. */
static void paint_cracked(SDL_Surface *s, int tx, int ty, int arg)
{
    paint_bricks(s, tx, ty, arg + 2, false, 0);
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            if ((px + py * 3 + arg) % 11 < 2) {
                paint_put(s, tx + px, ty + py, rgb_mix(brick_pixel(px, py, arg + 2, false), SNOW_HI, 45), 255);     // pale, frosted bricks
            }
        }
    }
    int x = 8 + arg * 2;
    for (int py = 0; py < TILE_SIZE; py++) {                    /* the crack: a zig-zag from the top to the bottom, with a branch */
        paint_put(s, tx + x, ty + py, INK, 255);
        paint_put(s, tx + x + 1, ty + py, BRICK_DEEP, 255);
        x += (py % 4 == 1) ? 1 : ((py % 4 == 3) ? -2 : 0);
        x = x < 2 ? 2 : (x > 13 ? 13 : x);
    }
    for (int k = 0; k < 4; k++) {
        paint_put(s, tx + 9 + k, ty + 5 + k / 2, INK, 255);     // a branch off the crack
    }
    paint_put(s, tx, ty, INK, 255);                             // chipped corners
    paint_put(s, tx + TILE_SIZE - 1, ty + TILE_SIZE - 1, INK, 255);
    paint_put(s, tx + TILE_SIZE - 1, ty, STEEL_LT, 255);
}

/* ---- The portcullis -------------------------------------------------------------------------------------------------- */

/* An iron-and-ice lattice: bars every four pixels with a cross bar twice, rivets at the crossings and a fringe of ice, clear between the bars so the corridor shows through. */
static void paint_gate(SDL_Surface *s, int tx, int ty, int arg)
{
    (void)arg;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int bar = 0; bar < 4; bar++) {
            const int x = tx + 1 + bar * 4;
            paint_put(s, x, ty + py, STEEL_DK, 255);            // shade (left)
            paint_put(s, x + 1, ty + py, STEEL, 255);
            paint_put(s, x + 2, ty + py, STEEL_LT, 255);        // lit (right)
        }
    }
    for (int cross = 0; cross < 2; cross++) {
        const int y = ty + 3 + cross * 8;
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_put(s, tx + px, y, STEEL_LT, 255);
            paint_put(s, tx + px, y + 1, STEEL, 255);
            paint_put(s, tx + px, y + 2, STEEL_DK, 255);
        }
        for (int bar = 0; bar < 4; bar++) {
            paint_put(s, tx + 2 + bar * 4, y + 1, RIVET, 255);  // a rivet at each crossing
        }
    }
    for (int bar = 0; bar < 4; bar++) {                         /* ice clinging to the bars, a point at each bottom */
        paint_put(s, tx + 2 + bar * 4, ty + 14, ICE_LIT, 255);
        paint_put(s, tx + 2 + bar * 4, ty + 15, ICE_HI, 255);
    }
}

/* ---- Planks: the drawbridge's deck and the balconies -------------------------------------------------------------------- */

/* A plank walkway one tile deep... a beam two rows thick of weathered wood with an iron band at each end and a rim of snow along the top: arg 0 left end, 1 middle, 2 right end. */
static void paint_plank(SDL_Surface *s, int tx, int ty, int arg)
{
    static const uint32_t k_wood[4] = { 0x3a2640, 0x5c3a4c, 0x84586a, 0xb08494 };      /* the wood goes violet-brown in the twilight */
    for (int px = 0; px < TILE_SIZE; px++) {
        const uint32_t h = hash2(px, arg, 0x1d77u);
        paint_put(s, tx + px, ty, SNOW_HI, 255);
        paint_put(s, tx + px, ty + 1, px > 8 ? SNOW : SNOW_SH, 255);
        paint_put(s, tx + px, ty + 2, k_wood[3], 255);
        paint_put(s, tx + px, ty + 3, h % 5u == 0 ? k_wood[1] : k_wood[2], 255);
        paint_put(s, tx + px, ty + 4, h % 7u == 0 ? k_wood[0] : k_wood[1], 255);
        paint_put(s, tx + px, ty + 5, INK, 255);
    }
    if (arg == 0) {
        paint_put(s, tx, ty + 1, 0, 0);
    }
    if (arg == 2) {
        paint_put(s, tx + TILE_SIZE - 1, ty + 1, 0, 0);
    }
    const int band = arg == 0 ? 2 : (arg == 2 ? 12 : -1);
    if (band >= 0) {
        for (int py = 2; py < 5; py++) {
            paint_put(s, tx + band, ty + py, STEEL_LT, 255);
            paint_put(s, tx + band + 1, ty + py, STEEL_DK, 255);
        }
        paint_put(s, tx + band, ty + 3, RIVET, 255);
    }
}

/* ---- The crumbling ledge ------------------------------------------------------------------------------------------------ */

/* A slab of loose snow brick: the walkway's bricks chipped and gappy under its cap, cracks already in the mortar. arg = edge flags. */
static void paint_ledge(SDL_Surface *s, int tx, int ty, int arg)
{
    paint_top(s, tx, ty, 1 * 4 + arg);
    for (int k = 0; k < 6; k++) {                               /* loose pieces: dark chips where a brick has started to go */
        paint_put(s, tx + 2 + (k * 5) % 12, ty + 6 + (k * 3) % 9, k % 2 ? INK : BRICK_DEEP, 255);
    }
    for (int py = 9; py < TILE_SIZE; py++) {                    /* the underside is ragged: nothing under the slab */
        const uint32_t h = hash2(py, arg, 0x71c5u);
        for (int px = 0; px < TILE_SIZE; px++) {
            if (py - 9 > (int)((hash2(px, arg, 0x3e19u) % 4u)) + 1 - (int)(h % 2u) && py > 10) {
                paint_put(s, tx + px, ty + py, 0, 0);
            }
        }
    }
}

void fort_tiles_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < FORT_TOP_LOOKS * 4; i++) {
        sprite_define(defs, SPRITE_FORT_TOP_0 + i, TILE_SIZE, TILE_SIZE, paint_top, i);
        sprite_define(defs, SPRITE_FORT_WALL_0 + i, TILE_SIZE, TILE_SIZE, paint_wall, i);
        sprite_define(defs, SPRITE_FORT_GLAZE_0 + i, TILE_SIZE, TILE_SIZE, paint_glaze, i);
    }
    for (int i = 0; i < FORT_BLOCK_LOOKS * 2; i++) {
        sprite_define(defs, SPRITE_FORT_BLOCK_0 + i, TILE_SIZE, TILE_SIZE, paint_block, i);
    }
    for (int i = 0; i < FORT_CRACKED_LOOKS; i++) {
        sprite_define(defs, SPRITE_FORT_CRACKED_0 + i, TILE_SIZE, TILE_SIZE, paint_cracked, i);
    }
    sprite_define(defs, SPRITE_FORT_GATE, TILE_SIZE, TILE_SIZE, paint_gate, 0);
    for (int i = 0; i < FORT_PLANK_PIECES; i++) {
        sprite_define(defs, SPRITE_FORT_PLANK_0 + i, TILE_SIZE, TILE_SIZE, paint_plank, i);
    }
    for (int i = 0; i < 4; i++) {
        sprite_define(defs, SPRITE_FORT_LEDGE_0 + i, TILE_SIZE, TILE_SIZE, paint_ledge, i);
    }
}
