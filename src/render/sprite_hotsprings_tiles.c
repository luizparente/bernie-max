/*
 * sprite_hotsprings_tiles.c - The Hot Springs' tiles (see sprite_hotsprings_tiles.h).
 */
#include "render/sprite_hotsprings_tiles.h"

#include "core/config.h"
#include "presentation/tilestyle.h"
#include "render/paint.h"

#define INK         0x14102a
#define STONE_HI    0xa296b4        /* volcanic stone, lit edge to crevice */
#define STONE_LIT   0x766a90
#define STONE       0x524870
#define STONE_SH    0x3a3156
#define CREVICE     0x221b3a
#define EMBER       0xc86a5a        /* warmth glowing in a crack */
#define SNOW_HI     0xffffff
#define SNOW        0xf2f0fc
#define SNOW_SH     0xc8cae8
#define SNOW_DEEP   0x93a0cc
#define PEACH       0xf6c8b4        /* the sunset caught on a wet lip */
#define LIP         0xb89cb0
#define LIP_SH      0x7e6a8e
#define MOSS_HI     0xbce48c
#define MOSS        0x6eb466
#define MOSS_SH     0x36785a
#define ALGAE       0x8affd4
#define JADE_HI     0xe0fff0
#define JADE        0x6fd0b8
#define JADE_DEEP   0x2f8088
#define MASON_HI    0xe8dcd4
#define MASON_LIT   0xc4b4b8
#define MASON       0x9c8c9c
#define MASON_SH    0x74667e
#define WOOD_HI     0xf0bc7c
#define WOOD_LIT    0xd08e54
#define WOOD        0xa46440
#define WOOD_SH     0x6e3c30
#define RED_LIT     0xf06448
#define RED         0xc2342e
#define RED_SH      0x80202c
#define GOLD        0xf6cc58
#define BAM_HI      0xf8eaa4
#define BAM         0xd2b058
#define BAM_SH      0x9a7834
#define BAM_DEEP    0x5e4620
#define ROPE_HI     0xecd4a0
#define ROPE        0xc09a68
#define ROPE_SH     0x7e5c40

/* The nearest and second nearest of the tile's stone centres, wrapping so tiles meet without a seam. */
typedef struct Cell {
    int index;
    float near, next;
    float dx, dy;           /* from the nearest centre */
} Cell;

static Cell cell_at(int px, int py, int look)
{
    static const int k_x[] = { 3, 12, 8, 15 }, k_y[] = { 2, 6, 11, 14 };
    Cell cell = { 0, 1e9f, 1e9f, 0.0f, 0.0f };
    for (int k = 0; k < 4; k++) {
        const int cx = (k_x[k] + (int)(hash2(k, look, 0x57a1u) % 4u) + look * 5) % TILE_SIZE;
        const int cy = (k_y[k] + (int)(hash2(k, look, 0x57a2u) % 3u)) % TILE_SIZE;
        for (int wx = -1; wx <= 1; wx++) {
            for (int wy = -1; wy <= 1; wy++) {
                const float dx = (float)(px - cx - wx * TILE_SIZE), dy = (float)(py - cy - wy * TILE_SIZE) * 1.6f;
                const float d = SDL_fabsf(dx) * 0.45f + SDL_fabsf(dy) * 0.45f + SDL_sqrtf(dx * dx + dy * dy) * 0.55f;     /* squared-off slabs, not pebbles */
                if (d < cell.near) {
                    cell = (Cell){ k, d, cell.near, dx, dy };
                } else if (d < cell.next) {
                    cell.next = d;
                }
            }
        }
    }
    return cell;
}

static uint32_t stone_pixel(int px, int py, int look, bool deep)
{
    const Cell c = cell_at(px, py, look);
    if (c.next - c.near < 1.0f) {
        return hash2(px, py, 0x3e1du + (uint32_t)look) % 53u == 0 ? EMBER : CREVICE;
    }
    const float light = (c.dx - c.dy) / 6.5f + ((float)bayer4(px, py) - 7.5f) / 40.0f;
    const bool dark = hash2(c.index, look, 0x99u) % 3u == 0;
    if (deep) {                                                     /* far under the lip: quiet, so what stands against it reads */
        return light > 0.62f ? STONE : (light > -0.45f ? STONE_SH : (bayer4(px, py) < 6 ? CREVICE : STONE_SH));
    }
    if (light > 0.62f) {
        return dark ? STONE_LIT : STONE_HI;
    }
    if (light > 0.20f) {
        return dark ? STONE : STONE_LIT;
    }
    if (light > -0.55f) {
        return STONE;
    }
    return STONE_SH;
}

static void paint_stone(SDL_Surface *s, int tx, int ty, int look, bool deep, int edges)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_put(s, tx + px, ty + py, stone_pixel(px, py, look, deep), 255);
        }
    }
    for (int py = 0; py < TILE_SIZE; py++) {
        if (edges & TILE_EDGE_LEFT) {
            paint_put(s, tx, ty + py, INK, 255);
            paint_put(s, tx + 1, ty + py, CREVICE, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, INK, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + py, deep ? STONE_LIT : STONE_HI, 255);
        }
    }
}

static void round_top(SDL_Surface *s, int tx, int ty, int edges)
{
    if (edges & TILE_EDGE_LEFT) {
        paint_put(s, tx, ty, 0, 0);
        paint_put(s, tx + 1, ty, 0, 0);
        paint_put(s, tx, ty + 1, 0, 0);
    }
    if (edges & TILE_EDGE_RIGHT) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
        paint_put(s, tx + TILE_SIZE - 2, ty, 0, 0);
        paint_put(s, tx + TILE_SIZE - 1, ty + 1, 0, 0);
    }
}

/* The trail: stone under a deep, soft cap of snow with drips. arg = look * 4 + edge flags. */
static void paint_snow_top(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4, edges = arg % 4;
    paint_stone(s, tx, ty, look, false, edges);
    for (int px = 0; px < TILE_SIZE; px++) {
        const int cap = 4 + (int)(hash2(px / 3, look, 0x51au) % 3u);
        for (int py = 0; py < cap; py++) {
            const uint32_t rgb = py == 0 ? SNOW_HI : (py >= cap - 1 ? SNOW_DEEP : (py >= cap - 2 ? SNOW_SH : SNOW));
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
        paint_put(s, tx + px, ty + cap, CREVICE, 255);
        if (hash2(px, look, 0x51bu) % 7u == 0) {
            paint_put(s, tx + px, ty + cap, SNOW_SH, 255);
            paint_put(s, tx + px, ty + cap + 1, SNOW_DEEP, 255);
        }
    }
    paint_put(s, tx + 2 + look * 4, ty + 2, SNOW_SH, 255);
    paint_put(s, tx + 3 + look * 4, ty + 2, SNOW_SH, 255);
    round_top(s, tx, ty, edges);
}

/* Past the trail: a wet stone lip catching the sunset, moss spilling over it, a speck of glowing algae. arg = look * 4 + edge flags. */
static void paint_moss_top(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4, edges = arg % 4;
    paint_stone(s, tx, ty, look, false, edges);
    for (int px = 0; px < TILE_SIZE; px++) {
        paint_put(s, tx + px, ty, hash2(px, look, 0x61au) % 5u == 0 ? 0xfff0e0 : PEACH, 255);
        paint_put(s, tx + px, ty + 1, LIP, 255);
        paint_put(s, tx + px, ty + 2, LIP_SH, 255);
        paint_put(s, tx + px, ty + 3, CREVICE, 255);
    }
    paint_put(s, tx + 5 + look * 3, ty + 1, LIP_SH, 255);
    paint_put(s, tx + 5 + look * 3, ty + 2, CREVICE, 255);
    const int from = (look * 7 + 1) % 9;
    for (int k = 0; k < 7; k++) {                               /* one cushion of moss, hanging in strands */
        const int px = from + k;
        const int fall = 2 + (int)(hash2(px, look, 0x61bu) % 4u) - (k == 0 || k == 6 ? 2 : 0);
        for (int py = 0; py <= fall; py++) {
            paint_put(s, tx + px, ty + py, py == 0 ? MOSS_HI : (py == fall ? MOSS_SH : MOSS), 255);
        }
    }
    if (look != 1) {
        paint_put(s, tx + (from + 9) % 15, ty + 4, ALGAE, 255);
        paint_put(s, tx + (from + 9) % 15, ty + 5, JADE_DEEP, 255);
    }
    round_top(s, tx, ty, edges);
}

static void paint_deep(SDL_Surface *s, int tx, int ty, int arg)
{
    paint_stone(s, tx, ty, arg / 4, true, arg % 4);
}

/* Wet, slippery rock: a glassy skin of water over the stone, long pale reflections of jade and sky. arg = look * 4 + edge flags. */
static void paint_wet(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4, edges = arg % 4;
    paint_stone(s, tx, ty, look, true, edges);
    for (int px = 0; px < TILE_SIZE; px++) {
        paint_put(s, tx + px, ty, (px + look * 5) % 11 < 4 ? SNOW_HI : JADE_HI, 255);
        paint_put(s, tx + px, ty + 1, JADE, 255);
        paint_put(s, tx + px, ty + 2, (px + look * 3) % 7 < 3 ? JADE : JADE_DEEP, 255);
        paint_put(s, tx + px, ty + 3, bayer4(px, 3) < 8 ? JADE_DEEP : STONE_SH, 255);
    }
    for (int k = 0; k < 5; k++) {                               /* a slanting streak of shine down the face */
        paint_put(s, tx + 11 - k + look * 2 - 2, ty + 5 + k, k < 2 ? JADE_HI : JADE, 255);
        paint_put(s, tx + 4 - k / 2 + look * 3, ty + 9 + k, JADE_DEEP, 255);
    }
    round_top(s, tx, ty, edges);
}

/* A block of the old bathhouse's footing: dressed stone, a bevel, moss in the joint. arg = look * 2 + (open above). */
static void paint_block(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 2;
    const bool open = arg % 2 != 0;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            uint32_t rgb = (hash2(px / 2, py / 2, 0x71u + (uint32_t)look) % 5u == 0) ? MASON_SH : MASON;
            if (px == 0 || py == TILE_SIZE - 1) {
                rgb = INK;
            } else if (py == 0 || px == TILE_SIZE - 1) {
                rgb = INK;
            } else if (py == 1 || px == TILE_SIZE - 2) {
                rgb = MASON_HI;
            } else if (py == 2 || px == TILE_SIZE - 3) {
                rgb = MASON_LIT;
            } else if (py == TILE_SIZE - 2 || px == 1) {
                rgb = CREVICE;
            } else if (py == TILE_SIZE - 3 || px == 2) {
                rgb = MASON_SH;
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    static const char *const k_carve[2][6] = { { ".dddd.", "d....l", "d.dd.l", "d.l..l", "d..llx", ".llll." },        /* a water swirl, and a crane's foot */
                                               { "...d..", "d..d.l", ".d.dl.", "..ddl.", "...d..", "..dll." } };
    for (int j = 0; j < 6; j++) {
        for (int i = 0; i < 6; i++) {
            if (k_carve[look][j][i] == 'd') {
                paint_put(s, tx + 5 + i, ty + 5 + j, CREVICE, 255);
            } else if (k_carve[look][j][i] == 'l') {
                paint_put(s, tx + 5 + i, ty + 5 + j, MASON_HI, 255);
            }
        }
    }
    if (open) {
        for (int px = 1; px < TILE_SIZE - 1; px++) {
            if (hash2(px, look, 0x72u) % 3u != 0) {
                paint_put(s, tx + px, ty, px > 7 ? MOSS_HI : MOSS, 255);
                paint_put(s, tx + px, ty + 1, MOSS_SH, 255);
            }
        }
    }
}

/* The bathhouse deck: a top of cedar boards over a red-lacquered fascia with brass nails. arg = 0 left end, 1 middle, 2 right end. */
static void paint_deck(SDL_Surface *s, int tx, int ty, int piece)
{
    for (int px = 0; px < TILE_SIZE; px++) {
        const bool seam = px % 8 == 7;
        paint_put(s, tx + px, ty, seam ? WOOD_SH : WOOD_HI, 255);
        paint_put(s, tx + px, ty + 1, seam ? WOOD_SH : (px % 8 == 6 ? WOOD_HI : WOOD_LIT), 255);
        paint_put(s, tx + px, ty + 2, seam ? INK : (hash2(px, 0, 0x81u) % 4u == 0 ? WOOD_SH : WOOD), 255);
        paint_put(s, tx + px, ty + 3, INK, 255);
        paint_put(s, tx + px, ty + 4, RED_LIT, 255);
        paint_put(s, tx + px, ty + 5, RED, 255);
        paint_put(s, tx + px, ty + 6, RED_SH, 255);
        paint_put(s, tx + px, ty + 7, INK, 255);
    }
    paint_put(s, tx + 4, ty + 5, GOLD, 255);
    paint_put(s, tx + 12, ty + 5, GOLD, 255);
    if (piece != 1) {
        const int x = piece == 0 ? 0 : TILE_SIZE - 1, in = piece == 0 ? 1 : -1;
        for (int py = 0; py < 8; py++) {
            paint_put(s, tx + x, ty + py, INK, 255);
        }
        paint_put(s, tx + x + in, ty + 4, GOLD, 255);
        paint_put(s, tx + x + in, ty + 5, GOLD, 255);
        paint_put(s, tx + x + in, ty + 6, 0x9a7020, 255);
        paint_put(s, tx + x, ty, 0, 0);
    }
}

/* The bamboo ledge: two green-gold canes lashed with rope. arg as the deck's. */
static void paint_bamboo(SDL_Surface *s, int tx, int ty, int piece)
{
    for (int px = 0; px < TILE_SIZE; px++) {
        const bool node = px % 9 == 4;
        for (int cane = 0; cane < 2; cane++) {
            const int y = ty + cane * 4;
            const int x = tx + px;
            paint_put(s, x, y, node ? BAM : BAM_HI, 255);
            paint_put(s, x, y + 1, node ? BAM_DEEP : BAM, 255);
            paint_put(s, x, y + 2, node ? BAM_DEEP : BAM_SH, 255);
            paint_put(s, x, y + 3, INK, 255);
        }
    }
    for (int k = 0; k < 2; k++) {                               /* the lashing */
        const int x = tx + 2 + k * 9;
        for (int py = 0; py < 8; py++) {
            paint_put(s, x + (py & 2 ? 1 : 0), ty + py, py % 2 == 0 ? ROPE_HI : ROPE_SH, 255);
            paint_put(s, x + 1 + (py & 2 ? 1 : 0), ty + py, ROPE, 255);
        }
    }
    if (piece != 1) {
        const int x = piece == 0 ? 0 : TILE_SIZE - 1;
        for (int py = 0; py < 8; py++) {
            paint_put(s, tx + x, ty + py, py == 3 || py == 7 ? INK : BAM_DEEP, 255);
        }
    }
}

/* A rotten plank: silvered, split, a bite out of it: it will not hold him long. arg = edge flags. */
static void paint_rotten(SDL_Surface *s, int tx, int ty, int edges)
{
    for (int px = 0; px < TILE_SIZE; px++) {
        const bool bite = px >= 6 && px <= 8;
        paint_put(s, tx + px, ty, px == 7 ? INK : 0xd8c4b0, 255);
        paint_put(s, tx + px, ty + 1, 0xa89484, 255);
        paint_put(s, tx + px, ty + 2, hash2(px, 1, 0x91u) % 3u == 0 ? 0x605058 : 0x8a7672, 255);
        paint_put(s, tx + px, ty + 3, 0x605058, 255);
        paint_put(s, tx + px, ty + 4, INK, 255);
        if (bite) {
            paint_put(s, tx + px, ty + 3, INK, 255);
            paint_put(s, tx + px, ty + 4, 0, 0);
            if (px == 7) {
                paint_put(s, tx + px, ty + 1, INK, 255);
                paint_put(s, tx + px, ty + 2, INK, 255);
            }
        }
    }
    paint_put(s, tx + 2, ty + 1, INK, 255);
    paint_put(s, tx + 13, ty + 1, INK, 255);
    paint_put(s, tx + 3, ty + 2, INK, 255);
    for (int py = 0; py < 5; py++) {
        if (edges & TILE_EDGE_LEFT) {
            paint_put(s, tx, ty + py, INK, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, INK, 255);
        }
    }
}

/* The rope ladder: two twisted ropes, wooden rungs knotted to them. arg = 1 at its top, where a peg holds it. */
static void paint_rope_ladder(SDL_Surface *s, int tx, int ty, int top)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int side = 0; side < 2; side++) {
            const int x = tx + (side == 0 ? 3 : 11);
            paint_put(s, x - 1, ty + py, INK, 255);
            paint_put(s, x, ty + py, (py + side) % 3 == 0 ? ROPE_SH : ROPE, 255);
            paint_put(s, x + 1, ty + py, (py + side) % 3 == 1 ? ROPE_SH : ROPE_HI, 255);
            paint_put(s, x + 2, ty + py, INK, 255);
        }
    }
    for (int rung = 0; rung < 2; rung++) {
        const int y = ty + 3 + rung * 8;
        for (int px = 2; px < 15; px++) {
            paint_put(s, tx + px, y - 1, INK, 255);
            paint_put(s, tx + px, y, WOOD_HI, 255);
            paint_put(s, tx + px, y + 1, WOOD, 255);
            paint_put(s, tx + px, y + 2, INK, 255);
        }
        paint_put(s, tx + 3, y, ROPE_HI, 255);
        paint_put(s, tx + 4, y + 1, ROPE_SH, 255);
        paint_put(s, tx + 11, y, ROPE_HI, 255);
        paint_put(s, tx + 12, y + 1, ROPE_SH, 255);
    }
    if (top != 0) {
        for (int side = 0; side < 2; side++) {
            const int x = tx + (side == 0 ? 2 : 10);
            for (int py = 0; py < 5; py++) {
                paint_put(s, x, ty + py, INK, 255);
                paint_put(s, x + 1, ty + py, WOOD_SH, 255);
                paint_put(s, x + 2, ty + py, WOOD_LIT, 255);
                paint_put(s, x + 3, ty + py, INK, 255);
            }
            paint_put(s, x + 1, ty, WOOD_HI, 255);
            paint_put(s, x + 2, ty, SNOW, 255);
        }
    }
}

void hotsprings_tiles_sprites_define(SpriteDef *defs)
{
    for (int look = 0; look < HOT_TILE_LOOKS; look++) {
        for (int edges = 0; edges < 4; edges++) {
            const int at = look * 4 + edges;
            sprite_define(defs, (SpriteId)(SPRITE_HOT_SNOW_0 + at), TILE_SIZE, TILE_SIZE, paint_snow_top, at);
            sprite_define(defs, (SpriteId)(SPRITE_HOT_MOSS_0 + at), TILE_SIZE, TILE_SIZE, paint_moss_top, at);
            sprite_define(defs, (SpriteId)(SPRITE_HOT_ROCK_0 + at), TILE_SIZE, TILE_SIZE, paint_deep, at);
            sprite_define(defs, (SpriteId)(SPRITE_HOT_WET_0 + at), TILE_SIZE, TILE_SIZE, paint_wet, at);
        }
    }
    for (int i = 0; i < HOT_BLOCK_LOOKS * 2; i++) {
        sprite_define(defs, (SpriteId)(SPRITE_HOT_BLOCK_0 + i), TILE_SIZE, TILE_SIZE, paint_block, i);
    }
    for (int i = 0; i < HOT_PIECES; i++) {
        sprite_define(defs, (SpriteId)(SPRITE_HOT_DECK_0 + i), TILE_SIZE, TILE_SIZE, paint_deck, i);
        sprite_define(defs, (SpriteId)(SPRITE_HOT_BAMBOO_0 + i), TILE_SIZE, TILE_SIZE, paint_bamboo, i);
    }
    for (int edges = 0; edges < 4; edges++) {
        sprite_define(defs, (SpriteId)(SPRITE_HOT_PLANK_0 + edges), TILE_SIZE, TILE_SIZE, paint_rotten, edges);
    }
    for (int top = 0; top < 2; top++) {
        sprite_define(defs, (SpriteId)(SPRITE_HOT_LADDER_0 + top), TILE_SIZE, TILE_SIZE, paint_rope_ladder, top);
    }
}
