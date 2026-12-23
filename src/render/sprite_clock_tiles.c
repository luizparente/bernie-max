/*
 * sprite_clock_tiles.[ch] - The Clocktower's tiles (see sprite_clock_tiles.h).
 */
#include "render/sprite_clock_tiles.h"

#include <math.h>

#include "core/config.h"
#include "render/paint.h"

#define INK         0x1c0e0a
#define BRASS_HI    0xfff0b0
#define BRASS_LIT   0xecbc4e
#define BRASS       0xbc8228
#define BRASS_SHADE 0x86541a
#define BRASS_DEEP  0x4e2e10
#define BRONZE_LIT  0x9a623c
#define BRONZE      0x6e4028
#define BRONZE_DARK 0x4a2a20
#define BRONZE_DEEP 0x2c1a1a
#define VERD_LIT    0x5cc0a8
#define VERD        0x2e8a7c
#define CHALK       0xd8d2c0
#define PANEL_LIT   0x3a5a66
#define PANEL       0x28404e
#define PANEL_DARK  0x1c2e3e
#define PANEL_DEEP  0x121e2c

static void put(SDL_Surface *s, int x, int y, uint32_t rgb)
{
    paint_put(s, x, y, rgb, 255);
}

/* A round rivet head: a lit crown, a shaded foot. */
static void rivet(SDL_Surface *s, int x, int y)
{
    put(s, x, y, BRASS_HI);
    put(s, x + 1, y, BRASS_LIT);
    put(s, x, y + 1, BRASS_LIT);
    put(s, x + 1, y + 1, BRASS_DEEP);
}

/* The bronze girder work: a flange above and below, a diagonal brace one way or the other between, dark daylight in the triangles. */
static uint32_t girder(int px, int py, int look, bool deep)
{
    const int brace = look % 2 == 0 ? px - (py - 3) : (TILE_SIZE - 1 - px) - (py - 3);
    if (py == 0 || py == 13) {
        return deep ? BRONZE_DARK : BRONZE_LIT;
    }
    if (py == 1 || py == 14) {
        return deep ? BRONZE_DEEP : BRONZE;
    }
    if (py == 2 || py == 15) {
        return INK;
    }
    if (px == 0) {
        return deep ? BRONZE_DARK : BRONZE;
    }
    if (px == 1) {
        return INK;
    }
    if (brace >= 1 && brace <= 4) {
        return brace == 1 ? (deep ? BRONZE : BRONZE_LIT) : (brace == 4 ? BRONZE_DEEP : BRONZE_DARK);
    }
    return ((px + py) % 2 == 0 && py < 7) ? PANEL_DEEP : BRONZE_DEEP;
}

static void paint_girder(SDL_Surface *s, int tx, int ty, int look, bool deep, int edges)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            put(s, tx + px, ty + py, girder(px, py, look, deep));
        }
    }
    if (look == 2) {                                            /* verdigris weeping from a flange */
        static const char *const k_drip[7] = { "lllv.", ".lvv.", "..lv.", "..vv.", "..l..", ".....", "..v.." };
        for (int r = 0; r < 7; r++) {
            for (int c = 0; c < 5; c++) {
                if (k_drip[r][c] != '.') {
                    put(s, tx + 7 + c, ty + 2 + r, k_drip[r][c] == 'l' ? VERD_LIT : VERD);
                }
            }
        }
    }
    put(s, tx + 3, ty, BRASS_LIT);
    put(s, tx + 3, ty + 1, BRONZE_DEEP);
    put(s, tx + 11, ty + 13, BRASS_LIT);
    put(s, tx + 11, ty + 14, BRONZE_DEEP);
    for (int py = 0; py < TILE_SIZE; py++) {
        if (edges & TILE_EDGE_LEFT) {
            put(s, tx, ty + py, INK);
            put(s, tx + 1, ty + py, BRONZE_DARK);
        }
        if (edges & TILE_EDGE_RIGHT) {
            put(s, tx + TILE_SIZE - 1, ty + py, INK);
            put(s, tx + TILE_SIZE - 2, ty + py, BRONZE_LIT);
        }
    }
}

/* The floor's top: a brass plate with a bright lip where feet pass, rivets and a seam, over the girder. arg = look * 4 + edge flags; looks 3 and 4 carry a numeral stencil and a chalk mark. */
static void paint_floor(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4;
    const int edges = arg % 4;
    paint_girder(s, tx, ty, look % 2, false, edges);
    for (int px = 0; px < TILE_SIZE; px++) {
        put(s, tx + px, ty, BRASS_HI);
        put(s, tx + px, ty + 1, BRASS_LIT);
        for (int py = 2; py < 7; py++) {                        /* aged brass under the worn bright lip */
            const bool warm = py == 2 || (py == 3 && (px + ty / 16) % 2 == 0) || (px * 5 + py * 3) % 13 == 0;
            put(s, tx + px, ty + py, warm ? BRASS : BRASS_SHADE);
        }
        put(s, tx + px, ty + 7, BRASS_DEEP);
        put(s, tx + px, ty + 8, INK);
        put(s, tx + px, ty + 9, BRONZE_DEEP);                    /* the plate's shadow on the work under it */
    }
    for (int py = 2; py < 8; py++) {                            /* the seam between plates */
        put(s, tx, ty + py, BRASS_DEEP);
        put(s, tx + 1, ty + py, BRASS_LIT);
    }
    if (look < 3) {                                             /* (a stencilled or chalked plate keeps its face clear) */
        rivet(s, tx + 3, ty + 4);
        rivet(s, tx + 12, ty + 4);
    }
    if (look == 3) {                                            /* a Roman numeral stencilled on the plate: III */
        for (int c = 0; c < 9; c++) {
            put(s, tx + 4 + c, ty + 2, BRASS_DEEP);
            put(s, tx + 4 + c, ty + 6, BRASS_DEEP);
            put(s, tx + 4 + c, ty + 7, BRASS_LIT);
        }
        for (int c = 5; c <= 11; c += 3) {
            for (int r = 3; r < 6; r++) {
                put(s, tx + c, ty + r, BRASS_DEEP);
                put(s, tx + c + 1, ty + r, BRASS_LIT);
            }
        }
    } else if (look == 4) {                                     /* chalked repair marks: four strokes struck through */
        for (int c = 4; c <= 10; c += 2) {
            for (int r = 2; r < 7; r++) {
                if (r != 5 || c != 6) {
                    put(s, tx + c, ty + r, CHALK);
                }
            }
        }
        for (int i = 0; i < 9; i++) {
            put(s, tx + 3 + i, ty + 6 - i / 2, CHALK);
        }
    }
    if (edges & TILE_EDGE_LEFT) {                               /* a gear tooth edge: the plate ends in a toothed bracket */
        paint_put(s, tx, ty, 0, 0);
        put(s, tx + 1, ty, INK);
        for (int py = 1; py < 9; py++) {
            put(s, tx, ty + py, INK);
        }
    }
    if (edges & TILE_EDGE_RIGHT) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
        put(s, tx + TILE_SIZE - 2, ty, INK);
        for (int py = 1; py < 9; py++) {
            put(s, tx + TILE_SIZE - 1, ty + py, INK);
            put(s, tx + TILE_SIZE - 2, ty + py, BRASS_HI);
        }
    }
}

static void paint_deep(SDL_Surface *s, int tx, int ty, int arg)
{
    paint_girder(s, tx, ty, arg / 4, true, arg % 4);
}

/* Engraved brass blocks: a bevelled plate, corner rivets and a sunk medallion with a numeral. arg = look * 2 + (open above). */
static void paint_block(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 2;
    const bool lid = arg % 2 != 0;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            uint32_t rgb = BRASS;
            if (px == 0 || py == 0 || px == 15 || py == 15) {
                rgb = INK;
            } else if (py == 1 || px == 14) {
                rgb = py == 1 && lid ? BRASS_HI : BRASS_LIT;
            } else if (py == 14 || px == 1) {
                rgb = BRASS_DEEP;
            } else if (py == 2) {
                rgb = BRASS_LIT;
            } else if (py == 13 || px == 2) {
                rgb = BRASS_SHADE;
            }
            put(s, tx + px, ty + py, rgb);
        }
    }
    for (int py = 3; py < 13; py++) {                           /* the sunk panel */
        for (int px = 3; px < 13; px++) {
            put(s, tx + px, ty + py, py == 3 || px == 3 ? BRONZE_DEEP : (py == 12 || px == 12 ? BRASS_LIT : BRASS_DEEP));
        }
    }
    static const char *const k_numeral[3][6] = { { "#.#.#.#", "#.#.#.#", ".#..#.#", ".#..#.#", "#.#.#.#", "#.#.#.#" },       /* XII */
                                                 { "#.#.#..", "#.#.#..", "#.#.#..", "#.#.#..", "#.#.#..", "#..#..." },       /* IV */
                                                 { "#.#..#.", "#.#..#.", "#.#..#.", "#.#..#.", "#.#..#.", ".#...#." } };     /* VI */
    for (int r = 0; r < 6; r++) {
        for (int c = 0; c < 7; c++) {
            if (k_numeral[look % 3][r][c] == '#') {
                put(s, tx + 5 + c - (look % 3 == 0 ? 0 : -1), ty + 5 + r, r < 3 ? BRASS_HI : BRASS_LIT);
            }
        }
    }
    rivet(s, tx + 2, ty + 2);
    rivet(s, tx + 12, ty + 2);
    put(s, tx + 2, ty + 13, BRASS_LIT);
    put(s, tx + 13, ty + 13, BRASS_LIT);
}

/* The breakable block: a little walnut gear box bound in brass, a cog on its face. */
static void paint_gearbox(SDL_Surface *s, int tx, int ty, int arg)
{
    (void)arg;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            uint32_t rgb = py % 5 == 4 ? BRONZE_DARK : (px + py < 10 || px > 11 ? BRONZE_LIT : BRONZE);
            if (px == 0 || py == 0 || px == 15 || py == 15) {
                rgb = INK;
            } else if (py == 1 || px == 14) {
                rgb = BRASS_LIT;
            } else if (py == 14 || px == 1) {
                rgb = BRASS_SHADE;
            }
            put(s, tx + px, ty + py, rgb);
        }
    }
    for (int py = 3; py < 13; py++) {
        for (int px = 3; px < 13; px++) {
            const float dx = (float)px + 0.5f - 8.0f;
            const float dy = (float)py + 0.5f - 8.0f;
            const float d = sqrtf(dx * dx + dy * dy);
            const float a = atan2f(dy, dx);
            const float reach = cosf(a * 8.0f) > 0.2f ? 5.0f : 3.8f;
            if (d <= reach) {
                put(s, tx + px, ty + py, d < 1.6f ? INK : (dx - dy > 2.0f ? BRASS_HI : (dx - dy < -2.0f ? BRASS_SHADE : BRASS_LIT)));
            } else if (d <= reach + 1.0f) {
                put(s, tx + px, ty + py, BRONZE_DEEP);
            }
        }
    }
    put(s, tx + 2, ty + 2, BRASS_HI);
    put(s, tx + 13, ty + 2, BRASS_HI);
}

/* The one-way catwalk: a brass walking strip on a lattice with daylight through it. piece 0 left end, 1 middle, 2 right end. */
static void paint_shelf(SDL_Surface *s, int tx, int ty, int piece)
{
    for (int px = 0; px < TILE_SIZE; px++) {
        put(s, tx + px, ty, BRASS_HI);
        put(s, tx + px, ty + 1, BRASS_LIT);
        put(s, tx + px, ty + 2, px % 4 == 1 ? BRASS_DEEP : BRASS);
        put(s, tx + px, ty + 3, BRASS_SHADE);
        put(s, tx + px, ty + 4, INK);
        const int zig = px % 8 < 4 ? px % 8 : 7 - px % 8;
        put(s, tx + px, ty + 5 + zig, BRONZE_LIT);
        put(s, tx + px, ty + 6 + zig, INK);
        put(s, tx + px, ty + 9, BRONZE);
        put(s, tx + px, ty + 10, INK);
    }
    if (piece != 1) {                                           /* an end: a toothed cheek */
        const int x = piece == 0 ? 0 : 13;
        for (int py = 0; py < 12; py++) {
            put(s, tx + x, ty + py, INK);
            put(s, tx + x + 1, ty + py, py == 0 ? BRASS_HI : BRASS);
            put(s, tx + x + 2, ty + py, INK);
        }
    }
}

/* A chain ladder: two bronze chains and brass rungs. piece 0/1 the run, 2 its top with the hooks. */
static void paint_ladder(SDL_Surface *s, int tx, int ty, int piece)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        const int k = (py + piece * 2) % 5;
        for (int side = 0; side < 2; side++) {
            const int x = side == 0 ? 2 : 12;
            put(s, tx + x - 1, ty + py, k < 3 ? INK : BRONZE_DEEP);
            put(s, tx + x, ty + py, k < 3 ? BRONZE : BRONZE_LIT);
            put(s, tx + x + 1, ty + py, k < 3 ? BRONZE_LIT : INK);
            put(s, tx + x + 2, ty + py, INK);
        }
    }
    for (int rung = 2; rung < TILE_SIZE; rung += 6) {
        for (int px = 3; px < 13; px++) {
            put(s, tx + px, ty + rung, BRASS_HI);
            put(s, tx + px, ty + rung + 1, BRASS);
            put(s, tx + px, ty + rung + 2, INK);
        }
    }
    if (piece == 2) {
        for (int px = 0; px < TILE_SIZE; px++) {
            put(s, tx + px, ty, BRASS_LIT);
            put(s, tx + px, ty + 1, INK);
        }
    }
}

/* The tower wall: dark teal-patina panelling, a raised frame, small rivets; it sits back behind the brass. arg = look. */
static void paint_wall(SDL_Surface *s, int tx, int ty, int look)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            uint32_t rgb = PANEL;
            if (px == 0 || py == 0) {
                rgb = PANEL_DEEP;
            } else if (py == 1 || px == 15) {
                rgb = PANEL_LIT;
            } else if (py == 15 || px == 1) {
                rgb = PANEL_DARK;
            } else if (px >= 4 && px <= 11 && py >= 4 && py <= 11) {
                rgb = (px == 4 || py == 11) ? PANEL_LIT : ((px == 11 || py == 4) ? PANEL_DEEP : PANEL_DARK);
            }
            put(s, tx + px, ty + py, rgb);
        }
    }
    if (look == 1) {
        for (int i = 6; i < 10; i++) {
            put(s, tx + i, ty + 6, PANEL_LIT);
            put(s, tx + i, ty + 9, PANEL_LIT);
        }
        put(s, tx + 7, ty + 7, PANEL_LIT);
        put(s, tx + 8, ty + 8, PANEL_LIT);
    }
    put(s, tx + 2, ty + 2, BRASS_SHADE);
    put(s, tx + 13, ty + 13, BRONZE_DARK);
}

void clock_tiles_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < CLOCK_FLOOR_LOOKS * 4; i++) {
        sprite_define(defs, SPRITE_CLOCK_FLOOR_0 + i, TILE_SIZE, TILE_SIZE, paint_floor, i);
    }
    for (int i = 0; i < CLOCK_DEEP_LOOKS * 4; i++) {
        sprite_define(defs, SPRITE_CLOCK_DEEP_0 + i, TILE_SIZE, TILE_SIZE, paint_deep, i);
    }
    for (int i = 0; i < CLOCK_BLOCK_LOOKS * 2; i++) {
        sprite_define(defs, SPRITE_CLOCK_BLOCK_0 + i, TILE_SIZE, TILE_SIZE, paint_block, i);
    }
    sprite_define(defs, SPRITE_CLOCK_GEARBOX, TILE_SIZE, TILE_SIZE, paint_gearbox, 0);
    for (int i = 0; i < CLOCK_SHELF_PIECES; i++) {
        sprite_define(defs, SPRITE_CLOCK_SHELF_0 + i, TILE_SIZE, TILE_SIZE, paint_shelf, i);
    }
    for (int i = 0; i < CLOCK_LADDER_PIECES; i++) {
        sprite_define(defs, SPRITE_CLOCK_LADDER_0 + i, TILE_SIZE, TILE_SIZE, paint_ladder, i);
    }
    for (int i = 0; i < CLOCK_WALL_LOOKS; i++) {
        sprite_define(defs, SPRITE_CLOCK_WALL_0 + i, TILE_SIZE, TILE_SIZE, paint_wall, i);
    }
}
