/*
 * sprite_wreck_tiles.[ch] - The Icebound Wreck's tiles (see sprite_wreck_tiles.h).
 */
#include "render/sprite_wreck_tiles.h"

#include "core/config.h"
#include "presentation/tilestyle.h"
#include "render/paint.h"

#define INK        0x120c0a     /* the ink round everything: a warm near-black */
#define WOOD_DEEP  0x2a1c14
#define WOOD_DARK  0x3e2a1e
#define WOOD       0x5a4230
#define WOOD_LIT   0x7e6144
#define WOOD_HI    0xa8865a
#define BRASS_DARK 0x7a5818
#define BRASS      0xb98a2e
#define BRASS_LIT  0xe8c25a
#define BRASS_HI   0xfff0a0
#define IRON_DARK  0x2a2a34
#define IRON       0x45454f
#define IRON_LIT   0x6e7080
#define RUST       0x8a4a2a
#define FROST_HI   0xf4fcff     /* the glaze: the lit edge */
#define FROST      0xcdeaf4
#define FROST_MID  0x93c6dc
#define FROST_DEEP 0x5f95b4
#define ROPE_DARK  0x6a5a3c
#define ROPE       0xa8946a
#define ROPE_LIT   0xd8c898
#define GHOST      0x5fd0a8     /* a faint green glow where the cursed crew has been */

/* ---- Planks: the deck under its glaze, the hull under the deck --------------------------------------------- */

/* The plank tone at (px, py): boards five pixels tall laid lengthways, a butt joint now and then, the grain in short dark streaks, a nail at each end of a board. */
static uint32_t plank_pixel(int px, int py, int look, bool deep)
{
    const int row = (py + look * 2) % 5;
    const int board = (py + look * 2) / 5;
    const uint32_t joint = hash2(board, look, 0x7ec1u);
    const bool seam_col = joint % 3u == 0 && px == 3 + (int)(joint >> 8) % 10;
    if (row == 4 || seam_col) {
        return deep ? WOOD_DEEP : WOOD_DARK;
    }
    uint32_t rgb = deep ? WOOD_DARK : WOOD;
    if (row == 0 && !deep) {
        rgb = WOOD_LIT;                                         /* the top edge of each board catches the light */
    }
    const uint32_t h = hash2(px / 3, py, (uint32_t)look * 13u + 0x31d5u);
    if (h % 5u == 0) {
        rgb = deep ? WOOD_DEEP : WOOD_DARK;
    } else if (h % 19u == 0 && !deep) {
        rgb = WOOD_LIT;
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
    }
    for (int py = 0; py < TILE_SIZE; py++) {
        if (edges & TILE_EDGE_LEFT) {
            paint_put(s, tx, ty + py, INK, 255);
            paint_put(s, tx + 1, ty + py, WOOD_DEEP, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, INK, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + py, deep ? WOOD : WOOD_HI, 255);
        }
    }
}

/* The deck: planks with a glaze of ice over their top three rows (frost white, pale, deep, the lit edge, glints and a few frozen drips down the board ends). arg = look * 4 + edge flags. */
static void paint_deck(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4;
    const int edges = arg % 4;
    paint_planks(s, tx, ty, look, false, edges);
    for (int px = 0; px < TILE_SIZE; px++) {
        const uint32_t h = hash2(px, look, 0x91a3u);
        const int glaze = 3 + (int)(h % 2u);                    /* the glaze is a little uneven */
        for (int py = 0; py < glaze; py++) {
            const uint32_t rgb = py == 0 ? (px > 8 ? FROST_HI : FROST) : (py == glaze - 1 ? FROST_DEEP : FROST_MID);
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
        if (h % 7u == 0) {                                      /* a drip frozen down the face */
            paint_put(s, tx + px, ty + glaze, FROST_MID, 255);
            paint_put(s, tx + px, ty + glaze + 1, FROST_DEEP, 255);
        }
    }
    paint_put(s, tx + 3 + look * 4, ty, 0xffffff, 255);         /* a glint */
    paint_put(s, tx + 4 + look * 4, ty + 1, 0xffffff, 255);
    if (edges & TILE_EDGE_LEFT) {
        paint_put(s, tx, ty, 0, 0);                             /* the glaze is rounded off at a plank's end */
    }
    if (edges & TILE_EDGE_RIGHT) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
}

/* The hull: darker planks, a rusted iron strap across some, a patch of frost, now and then a ghostly glow in a knot-hole. arg = look * 4 + edge flags. */
static void paint_hull(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4;
    paint_planks(s, tx, ty, look, true, arg % 4);
    if (look == 1) {
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_put(s, tx + px, ty + 6, IRON_DARK, 255);
            paint_put(s, tx + px, ty + 7, px % 5 == 2 ? RUST : IRON, 255);
            paint_put(s, tx + px, ty + 8, INK, 255);
        }
    }
    if (look == 2) {
        paint_put(s, tx + 8, ty + 8, INK, 255);                 /* a knot-hole with a faint glow in it */
        paint_put(s, tx + 9, ty + 8, GHOST, 255);
        paint_put(s, tx + 8, ty + 9, rgb_mix(GHOST, INK, 50), 255);
    }
    for (int k = 0; k < 5; k++) {                               /* a patch of frost clinging to the planks */
        paint_put(s, tx + 10 + k % 4, ty + 11 + (k * 3) % 4, k % 2 ? FROST_MID : FROST, 255);
    }
}

/* ---- Cargo crates, the blocks he climbs -------------------------------------------------------------------------- */

/* A slatted crate of dark wood with brass corners and a rope lashing, stencilled with a skull or an anchor: arg = look * 2 + (open above: the lid carries a cap of snow two or three rows deep). */
static void paint_crate(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 2;
    const bool lid = arg % 2 != 0;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            uint32_t rgb = WOOD;
            if (py % 5 == 4) {
                rgb = WOOD_DARK;                                /* the gaps between slats */
            } else if (py % 5 == 0 || px > 11) {
                rgb = WOOD_LIT;                                 /* light from the upper right */
            } else if (px < 3) {
                rgb = WOOD_DARK;
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    for (int i = 0; i < TILE_SIZE; i++) {                       /* the frame */
        paint_put(s, tx + i, ty, INK, 255);
        paint_put(s, tx + i, ty + TILE_SIZE - 1, INK, 255);
        paint_put(s, tx, ty + i, INK, 255);
        paint_put(s, tx + TILE_SIZE - 1, ty + i, INK, 255);
    }
    for (int k = 0; k < 4; k++) {                               /* brass corners */
        const int cx = (k % 2) ? TILE_SIZE - 4 : 1;
        const int cy = (k / 2) ? TILE_SIZE - 4 : 1;
        paint_put(s, tx + cx, ty + cy, BRASS_LIT, 255);
        paint_put(s, tx + cx + 1, ty + cy, BRASS, 255);
        paint_put(s, tx + cx, ty + cy + 1, BRASS, 255);
        paint_put(s, tx + cx + 1, ty + cy + 1, BRASS_DARK, 255);
        paint_put(s, tx + cx + 2, ty + cy + 2, BRASS_DARK, 255);
    }
    for (int i = 2; i < TILE_SIZE - 2; i++) {                   /* the rope lashing down the middle */
        paint_put(s, tx + 7, ty + i, i % 2 ? ROPE : ROPE_LIT, 255);
        paint_put(s, tx + 8, ty + i, ROPE_DARK, 255);
    }
    static const char *const mark[2][5] = {
        { ".###.", "#.#.#", ".###.", "..#..", ".#.#." },        /* a skull, ... */
        { "..#..", ".###.", "..#..", "#.#.#", ".###." }         /* ...an anchor */
    };
    for (int py = 0; py < 5; py++) {
        for (int px = 0; px < 5; px++) {
            if (mark[look][py][px] == '#' && px != 2) {
                paint_put(s, tx + 2 + (px < 2 ? px : px + 6), ty + 5 + py, ROPE_LIT, 255);
            }
        }
    }
    if (lid) {
        for (int px = 1; px < TILE_SIZE - 1; px++) {
            paint_put(s, tx + px, ty, px > 8 ? FROST_HI : FROST, 255);
            paint_put(s, tx + px, ty + 1, hash2(px, look, 0x77u) % 3u == 0 ? FROST_DEEP : FROST_MID, 255);
            if (hash2(px, look, 0x91u) % 3u != 0) {                                  /* a drift three rows deep, ragged along its lower edge */
                paint_put(s, tx + px, ty + 2, px > 8 ? FROST : FROST_MID, 255);
            }
        }
    }
}

/* ---- Treasure chests: the presents of this stage ------------------------------------------------------------------- */

/* A chest bound in brass (look 0) or in iron (look 1), its lid half open on a glint of gold, a frost cap on top, a ghostly wisp from the gap. */
static void paint_chest(SDL_Surface *s, int tx, int ty, int look)
{
    const uint32_t band = look == 0 ? BRASS : IRON;
    const uint32_t band_lit = look == 0 ? BRASS_LIT : IRON_LIT;
    const uint32_t band_dark = look == 0 ? BRASS_DARK : IRON_DARK;
    for (int py = 1; py < TILE_SIZE - 1; py++) {
        for (int px = 1; px < TILE_SIZE - 1; px++) {
            uint32_t rgb = py < 7 ? WOOD_LIT : WOOD;
            if (px > 11) {
                rgb = py < 7 ? WOOD_HI : WOOD_LIT;
            } else if (px < 3 || py > 12) {
                rgb = WOOD_DARK;
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    for (int i = 0; i < TILE_SIZE; i++) {                       /* the outline */
        paint_put(s, tx + i, ty, INK, 255);
        paint_put(s, tx + i, ty + TILE_SIZE - 1, INK, 255);
        paint_put(s, tx, ty + i, INK, 255);
        paint_put(s, tx + TILE_SIZE - 1, ty + i, INK, 255);
    }
    for (int px = 1; px < TILE_SIZE - 1; px++) {                /* the lid's seam and the straps */
        paint_put(s, tx + px, ty + 6, INK, 255);
        paint_put(s, tx + px, ty + 7, px > 11 ? band_lit : band_dark, 255);
    }
    for (int py = 1; py < TILE_SIZE - 1; py++) {
        paint_put(s, tx + 3, ty + py, py % 5 == 0 ? band_lit : band, 255);
        paint_put(s, tx + 12, ty + py, py % 5 == 0 ? band_lit : band, 255);
    }
    for (int dy = 0; dy < 3; dy++) {                            /* the lock plate, with a keyhole */
        for (int dx = 0; dx < 4; dx++) {
            paint_put(s, tx + 6 + dx, ty + 6 + dy, dy == 0 ? band_lit : band, 255);
        }
    }
    paint_put(s, tx + 7, ty + 7, INK, 255);
    paint_put(s, tx + 8, ty + 7, INK, 255);
    for (int px = 4; px < 12; px++) {                           /* the glint of gold between lid and body, and the frost cap */
        paint_put(s, tx + px, ty + 5, px % 2 ? BRASS_HI : BRASS_LIT, 255);
        paint_put(s, tx + px, ty + 1, px > 8 ? FROST_HI : FROST, 255);
    }
    paint_put(s, tx + 8 - look * 3, ty + 4, GHOST, 255);        /* the wisp */
    paint_put(s, tx + 9 - look * 3, ty + 3, rgb_mix(GHOST, FROST, 40), 255);
}

/* ---- Spars: a yardarm, a floating barrel --------------------------------------------------------------------------- */

/* A yardarm: a round spar (its top is the platform), lit along the top, with rope seizings; arg: 0 a left end, 1 a middle, 2 a right end. A cap of frost rides on it. */
static void paint_yard(SDL_Surface *s, int tx, int ty, int arg)
{
    for (int px = 0; px < TILE_SIZE; px++) {
        const int taper = (arg == 0 && px < 3) ? 3 - px : ((arg == 2 && px > 12) ? px - 12 : 0);
        for (int k = 0; k < 6 - taper; k++) {
            const int py = 3 + k + taper / 2;
            uint32_t rgb = k == 0 ? WOOD_HI : (k < 2 ? WOOD_LIT : (k < 4 ? WOOD : WOOD_DARK));
            if (k == 5 - taper) {
                rgb = WOOD_DEEP;
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
        paint_put(s, tx + px, ty + 2 + taper / 2, INK, 255);
        paint_put(s, tx + px, ty + 9 - taper + taper / 2, INK, 255);
        if (taper == 0) {
            paint_put(s, tx + px, ty + 1, px > 7 ? FROST_HI : FROST, 255);
            if (hash2(px, arg, 0x44u) % 2u == 0) {
                paint_put(s, tx + px, ty + 2, FROST_MID, 255);
            }
        }
    }
    const int lash = 4 + arg * 4;                               /* a rope seizing, with its hanging end */
    for (int k = 0; k < 6; k++) {
        paint_put(s, tx + lash, ty + 3 + k, k % 2 ? ROPE : ROPE_LIT, 255);
        paint_put(s, tx + lash + 1, ty + 3 + k, ROPE_DARK, 255);
    }
    paint_put(s, tx + lash, ty + 10, ROPE, 255);
    paint_put(s, tx + lash, ty + 11, ROPE_DARK, 255);
}

/* A floating barrel, only its top out of the black water (it is the platform): hooped staves, rimmed in frost; arg: 0 left half, 1 middle, 2 right half. */
static void paint_barrel(SDL_Surface *s, int tx, int ty, int arg)
{
    for (int py = 0; py < 7; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            if (arg == 0 && px < 2 - py / 3 && py > 0) {
                continue;                                       /* the barrel curves in at its ends */
            }
            if (arg == 2 && px > 13 + py / 3 && py > 0) {
                continue;
            }
            uint32_t rgb = py < 2 ? WOOD_HI : (py < 5 ? WOOD_LIT : WOOD);
            if ((px + arg * 5) % 6 == 0) {
                rgb = WOOD_DARK;                                /* the gaps between staves */
            }
            if (py == 3) {
                rgb = px % 3 == 0 ? IRON_LIT : IRON;            /* the iron hoop */
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
        paint_put(s, tx, ty + py, arg == 0 ? INK : 0, arg == 0 ? 255 : 0);
    }
    for (int px = 0; px < TILE_SIZE; px++) {
        paint_put(s, tx + px, ty + 7, INK, 255);
        paint_put(s, tx + px, ty + 8, px % 3 == 1 ? FROST_DEEP : 0x1c3a4a, 255);        /* the waterline, a ring of ripple */
    }
    for (int px = 1; px < TILE_SIZE - 1; px++) {
        paint_put(s, tx + px, ty, px > 8 ? FROST_HI : FROST, 255);                  /* frost rimming the top */
    }
}

/* ---- The frozen rope net ----------------------------------------------------------------------------------------------- */

/* A net of rope, frozen stiff: criss-cross strands with knots and a rim of frost; the full tile wide (a rope, not a ladder). arg: 0, 1 stretches; 2 its top, tied to the spar. */
static void paint_net(SDL_Surface *s, int tx, int ty, int arg)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const int a = (px + py + arg * 3) % 8;
            const int b = (px - py + 16 + arg * 3) % 8;
            if (a == 0 || b == 0) {
                const bool knot = a == 0 && b == 0;
                paint_put(s, tx + px, ty + py, knot ? ROPE_LIT : (px > 8 ? ROPE : ROPE_DARK), 255);
                if (!knot && px > 9 && (px + py) % 5 == 0) {
                    paint_put(s, tx + px, ty + py, FROST, 255);
                }
            }
        }
    }
    for (int py = 0; py < TILE_SIZE; py++) {                    /* the side ropes he holds */
        paint_put(s, tx + 2, ty + py, py % 4 == 1 ? ROPE_LIT : ROPE, 255);
        paint_put(s, tx + 3, ty + py, ROPE_DARK, 255);
        paint_put(s, tx + 12, ty + py, py % 4 == 1 ? ROPE_LIT : ROPE, 255);
        paint_put(s, tx + 13, ty + py, ROPE_DARK, 255);
    }
    if (arg == 2) {
        for (int px = 1; px < TILE_SIZE - 1; px++) {            /* the lashing to the spar above */
            paint_put(s, tx + px, ty + 1, px % 2 ? ROPE_LIT : ROPE, 255);
            paint_put(s, tx + px, ty + 2, ROPE_DARK, 255);
        }
        paint_put(s, tx + 7, ty, FROST_HI, 255);
    }
}

void wreck_tiles_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < WRECK_DECK_LOOKS * 4; i++) {
        sprite_define(defs, SPRITE_WRECK_DECK_0 + i, TILE_SIZE, TILE_SIZE, paint_deck, i);
    }
    for (int i = 0; i < WRECK_HULL_LOOKS * 4; i++) {
        sprite_define(defs, SPRITE_WRECK_HULL_0 + i, TILE_SIZE, TILE_SIZE, paint_hull, i);
    }
    for (int i = 0; i < WRECK_CRATE_LOOKS * 2; i++) {
        sprite_define(defs, SPRITE_WRECK_CRATE_0 + i, TILE_SIZE, TILE_SIZE, paint_crate, i);
    }
    for (int i = 0; i < WRECK_CHEST_LOOKS; i++) {
        sprite_define(defs, SPRITE_WRECK_CHEST_0 + i, TILE_SIZE, TILE_SIZE, paint_chest, i);
    }
    for (int i = 0; i < WRECK_SPAR_PIECES; i++) {
        sprite_define(defs, SPRITE_WRECK_YARD_0 + i, TILE_SIZE, TILE_SIZE, paint_yard, i);
        sprite_define(defs, SPRITE_WRECK_BARREL_0 + i, TILE_SIZE, TILE_SIZE, paint_barrel, i);
    }
    for (int i = 0; i < WRECK_NET_PIECES; i++) {
        sprite_define(defs, SPRITE_WRECK_NET_0 + i, TILE_SIZE, TILE_SIZE, paint_net, i);
    }
}
