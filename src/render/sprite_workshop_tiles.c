/*
 * sprite_workshop_tiles.[ch] - The Elf Workshop's tiles (see sprite_workshop_tiles.h).
 */
#include "render/sprite_workshop_tiles.h"

#include "core/config.h"
#include "presentation/tilestyle.h"
#include "render/paint.h"

#define OUTLINE    0x1e1008    /* the ink round everything: a warm near-black */
#define WOOD_DEEP  0x3a2214
#define WOOD_DARK  0x573520
#define WOOD       0x7a4e2c
#define WOOD_LIT   0x9c6a3c
#define WOOD_HI    0xc58f52
#define IRON_DEEP  0x1a1822
#define IRON_DARK  0x2a2634
#define IRON       0x42394e
#define IRON_LIT   0x645874
#define IRON_HI    0x8e82a0
#define BRASS_DARK 0x8a5a14
#define BRASS      0xd9a22e
#define BRASS_LIT  0xf6d062
#define BRASS_HI   0xfff2a8
#define LAMP       0xffb04a    /* the amber lamp light along a lower edge */

/* ---- The floor: worn planks bound in iron --------------------------------------------------------------- */

/* The plank tone at (px, py): boards eight pixels wide laid lengthways, each lit along its top edge (the light comes from the upper right), with a long grain, a butt joint now and then and a few nail heads. */
static uint32_t plank_pixel(int px, int py, int look, bool deep)
{
    const int row = (py + look * 3) % 8;
    const int board = (py + look * 3) / 8;
    const bool seam_row = row == 7;
    const uint32_t joint = hash2(board, look, 0x4d1au);
    const bool seam_col = joint % 3u == 0 && px == 3 + (int)(joint >> 8) % 10;       /* a butt joint in one board in three */
    if (seam_row || seam_col) {
        return deep ? WOOD_DEEP : WOOD_DARK;
    }
    uint32_t rgb = deep ? WOOD_DARK : WOOD;
    if (row == 0 && !deep) {
        rgb = WOOD_LIT;                                         /* the top edge of each board catches the light */
    }
    const uint32_t h = hash2(px / 3, py, (uint32_t)look * 11u + 0x71c3u);
    if (h % 6u == 0) {
        rgb = deep ? WOOD_DEEP : WOOD_DARK;                     /* grain: short dark streaks along the board */
    } else if (h % 17u == 0 && !deep) {
        rgb = WOOD_LIT;
    }
    if (seam_col == false && row == 3 && (px == 1 || px == 14) && !deep) {
        rgb = IRON_DARK;                                        /* a nail head at each end of the board */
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
            paint_put(s, tx, ty + py, OUTLINE, 255);
            paint_put(s, tx + 1, ty + py, WOOD_DEEP, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, OUTLINE, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + py, WOOD_HI, 255);
        }
    }
}

/* The floor's top: planks under an iron binding strip with rivets and a brass-lit edge. arg = look * 4 + edge flags. */
static void paint_floor_top(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4;
    const int edges = arg % 4;
    paint_planks(s, tx, ty, look, false, edges);
    for (int px = 0; px < TILE_SIZE; px++) {
        paint_put(s, tx + px, ty, BRASS_LIT, 255);              /* a worn brass nosing, bright where feet pass */
        paint_put(s, tx + px, ty + 1, px % 5 == 2 ? IRON_HI : IRON_LIT, 255);
        paint_put(s, tx + px, ty + 2, IRON, 255);
        paint_put(s, tx + px, ty + 3, IRON_DARK, 255);
        paint_put(s, tx + px, ty + 4, OUTLINE, 255);
    }
    paint_put(s, tx + 2 + (look % 3) * 4, ty + 2, IRON_HI, 255);         /* rivets in the strip */
    paint_put(s, tx + 10 + (look % 2) * 3, ty + 2, IRON_HI, 255);
    if (edges & TILE_EDGE_LEFT) {
        paint_put(s, tx, ty, 0, 0);                             /* the end of the strip is rounded off */
    }
    if (edges & TILE_EDGE_RIGHT) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
}

static void paint_floor_deep(SDL_Surface *s, int tx, int ty, int arg)
{
    paint_planks(s, tx, ty, arg / 4, true, arg % 4);
}

/* ---- Toy-block crates: the blocks he climbs ------------------------------------------------------------- */

static const uint32_t k_paint[3][3] = {     /* lit, base, shade */
    { 0xff7a72, 0xd8343c, 0x8a1c2e },       /* cherry red */
    { 0x6fe0d0, 0x20a89c, 0x0e6a6a },       /* teal */
    { 0xffe27a, 0xf0b428, 0xa66e10 }        /* toy yellow */
};

/* A crate painted in a toy primary, framed in wood with brass corners, a big stencilled star between: arg = look * 2 + (open above: the lid's lit edge). */
static void paint_block(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 2;
    const bool lid = arg % 2 != 0;
    const uint32_t *c = k_paint[look];
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            uint32_t rgb = c[1];
            if (px + py < 9) {
                rgb = c[0];                                     /* the light comes from the upper right: so the diagonal glow sits there */
            }
            if ((px - py) > 4 && px > 9) {
                rgb = c[0];
            } else if (px < 3 || py > 12) {
                rgb = c[2];
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    for (int i = 0; i < TILE_SIZE; i++) {                       /* the wooden frame */
        paint_put(s, tx + i, ty, OUTLINE, 255);
        paint_put(s, tx + i, ty + 1, lid ? WOOD_HI : WOOD_LIT, 255);
        paint_put(s, tx + i, ty + TILE_SIZE - 1, OUTLINE, 255);
        paint_put(s, tx + i, ty + TILE_SIZE - 2, WOOD_DEEP, 255);
        paint_put(s, tx, ty + i, OUTLINE, 255);
        paint_put(s, tx + 1, ty + i, WOOD_DARK, 255);
        paint_put(s, tx + TILE_SIZE - 1, ty + i, OUTLINE, 255);
        paint_put(s, tx + TILE_SIZE - 2, ty + i, WOOD_LIT, 255);
    }
    paint_put(s, tx + 1, ty + 1, WOOD, 255);
    for (int k = 0; k < 4; k++) {                               /* brass corners */
        const int cx = (k % 2) ? TILE_SIZE - 4 : 2;
        const int cy = (k / 2) ? TILE_SIZE - 4 : 2;
        paint_put(s, tx + cx, ty + cy, BRASS_LIT, 255);
        paint_put(s, tx + cx + 1, ty + cy, BRASS, 255);
        paint_put(s, tx + cx, ty + cy + 1, BRASS, 255);
        paint_put(s, tx + cx + 1, ty + cy + 1, BRASS_DARK, 255);
    }
    /* The stencil: a five-point star in cream, shaded on its lower left. */
    static const char *const star[7] = { "...#...", "...#...", "#######", ".#####.", "..###..", ".##.##.", ".#...#." };
    for (int py = 0; py < 7; py++) {
        for (int px = 0; px < 7; px++) {
            if (star[py][px] == '#') {
                paint_put(s, tx + 4 + px, ty + 4 + py, (px + py > 7 || px < 2) ? 0xe8d6b0 : 0xfff6e0, 255);
            }
        }
    }
}

/* ---- Wrapped gift boxes: the breakable presents ------------------------------------------------------ */

static const uint32_t k_wrap[3][4] = {      /* paper lit, paper, paper shade, ribbon */
    { 0xff8c80, 0xd8343c, 0x8a1c2e, 0xf6d062 },
    { 0x7fe8d8, 0x20a89c, 0x0e6a6a, 0xfff0d6 },
    { 0xffe68a, 0xf0b428, 0xa66e10, 0xd8343c }
};

static void paint_gift(SDL_Surface *s, int tx, int ty, int look)
{
    const uint32_t *c = k_wrap[look];
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const bool border = px == 0 || py == 0 || px == TILE_SIZE - 1 || py == TILE_SIZE - 1;
            uint32_t rgb = c[1];
            if (px + py < 10 || (px > 11 && py < 8)) {
                rgb = c[0];
            } else if (px < 3 || py > 12 || px + py > 22) {
                rgb = c[2];
            }
            if ((px + py) % 4 == 0 && px > 2 && py > 2 && px < 13 && py < 13 && rgb == c[1]) {
                rgb = rgb_mix(c[1], c[0], 40);                  /* the paper's printed dots */
            }
            paint_put(s, tx + px, ty + py, border ? OUTLINE : rgb, 255);
        }
    }
    for (int i = 1; i < TILE_SIZE - 1; i++) {                   /* the ribbon: a cross, shaded on one side */
        paint_put(s, tx + 7, ty + i, c[3], 255);
        paint_put(s, tx + 8, ty + i, rgb_mix(c[3], OUTLINE, 30), 255);
        paint_put(s, tx + i, ty + 7, c[3], 255);
        paint_put(s, tx + i, ty + 8, rgb_mix(c[3], OUTLINE, 30), 255);
    }
    for (int px = 4; px <= 11; px++) {                          /* the bow */
        const int lift = px < 7 || px > 8 ? 2 : 0;
        paint_put(s, tx + px, ty + 4 - (lift ? 1 : 0), c[3], 255);
        paint_put(s, tx + px, ty + 3, px == 7 || px == 8 ? OUTLINE : rgb_mix(c[3], OUTLINE, 55), 255);
    }
    paint_put(s, tx + 11, ty + 2, 0xffffff, 255);               /* a glint on the ribbon */
}

/* ---- The iron grating: a one-way catwalk, 6 rows thick, flush with the top of its tile --------------------------- */

/* arg: 0 a left end, 1 a middle, 2 a right end. */
static void paint_grate(SDL_Surface *s, int tx, int ty, int arg)
{
    for (int py = 0; py < 6; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            uint32_t rgb = IRON;
            if (py == 0) {
                rgb = BRASS_LIT;                                /* a brass edge, lit */
            } else if (py == 1) {
                rgb = IRON_HI;
            } else if (py == 5) {
                rgb = IRON_DEEP;
            } else if ((px + py) % 4 < 2) {
                rgb = IRON_DARK;                                /* the grating's diagonal bars */
            }
            const bool end = (arg == 0 && px == 0) || (arg == 2 && px == TILE_SIZE - 1);
            paint_put(s, tx + px, ty + py, end ? OUTLINE : rgb, 255);
        }
    }
    for (int px = 0; px < TILE_SIZE; px++) {
        paint_put(s, tx + px, ty + 6, OUTLINE, 255);
    }
    paint_put(s, tx + 3, ty + 2, IRON_HI, 255);                 /* a rivet at each side of the tile */
    paint_put(s, tx + 12, ty + 2, IRON_HI, 255);
    if (arg == 0) {
        paint_put(s, tx, ty, 0, 0);
    } else if (arg == 2) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
}

/* ---- The pipe ladder: arg 0 / 1 a stretch (the rungs shift), 2 its top (bolted to a bracket) ------------------------------- */

static void paint_pipe(SDL_Surface *s, int tx, int ty, int arg)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int side = 0; side < 2; side++) {
            const int x0 = side == 0 ? 0 : LADDER_SPRITE_W - 5;               /* two pipes, as far apart as the forest ladder's rails */
            paint_put(s, tx + x0, ty + py, OUTLINE, 255);
            paint_put(s, tx + x0 + 1, ty + py, BRASS_LIT, 255);
            paint_put(s, tx + x0 + 2, ty + py, BRASS, 255);
            paint_put(s, tx + x0 + 3, ty + py, BRASS_DARK, 255);
            paint_put(s, tx + x0 + 4, ty + py, OUTLINE, 255);
        }
        const bool rung = (py + (arg == 1 ? 3 : 0)) % 6 == 1;
        if (rung) {
            for (int px = 5; px < LADDER_SPRITE_W - 5; px++) {                   /* the rung runs from pipe to pipe */
                paint_put(s, tx + px, ty + py, px % 2 ? IRON_LIT : IRON_HI, 255);
                paint_put(s, tx + px, ty + py + 1, IRON_DEEP, 255);
            }
        }
    }
    if (arg == 2) {
        for (int px = 1; px < LADDER_SPRITE_W - 1; px++) {              /* the bracket the pipes are bolted to */
            paint_put(s, tx + px, ty, OUTLINE, 255);
            paint_put(s, tx + px, ty + 1, px < LADDER_SPRITE_W / 2 ? IRON_LIT : IRON, 255);
            paint_put(s, tx + px, ty + 2, IRON_DARK, 255);
            paint_put(s, tx + px, ty + 3, OUTLINE, 255);
        }
        paint_put(s, tx + 3, ty + 1, IRON_HI, 255);
        paint_put(s, tx + LADDER_SPRITE_W - 4, ty + 1, IRON_HI, 255);
    }
}

void workshop_tiles_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < WORKSHOP_FLOOR_LOOKS * 4; i++) {
        sprite_define(defs, SPRITE_WORKSHOP_FLOOR_0 + i, TILE_SIZE, TILE_SIZE, paint_floor_top, i);
        sprite_define(defs, SPRITE_WORKSHOP_DEEP_0 + i, TILE_SIZE, TILE_SIZE, paint_floor_deep, i);
    }
    for (int i = 0; i < WORKSHOP_BLOCK_LOOKS * 2; i++) {
        sprite_define(defs, SPRITE_WORKSHOP_BLOCK_0 + i, TILE_SIZE, TILE_SIZE, paint_block, i);
    }
    for (int i = 0; i < WORKSHOP_GIFT_LOOKS; i++) {
        sprite_define(defs, SPRITE_WORKSHOP_GIFT_0 + i, TILE_SIZE, TILE_SIZE, paint_gift, i);
    }
    for (int i = 0; i < WORKSHOP_GRATE_PIECES; i++) {
        sprite_define(defs, SPRITE_WORKSHOP_GRATE_0 + i, TILE_SIZE, TILE_SIZE, paint_grate, i);
    }
    for (int i = 0; i < WORKSHOP_PIPE_PIECES; i++) {
        sprite_define(defs, SPRITE_WORKSHOP_PIPE_0 + i, LADDER_SPRITE_W, TILE_SIZE, paint_pipe, i);
    }
}
