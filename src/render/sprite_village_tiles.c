/*
 * sprite_village_tiles.[ch] - Gingerbread Village's tiles (see sprite_village_tiles.h).
 */
#include "render/sprite_village_tiles.h"

#include "core/config.h"
#include "render/paint.h"

#define OUTLINE     0x2c1608    /* cocoa: the ink round everything */
#define DOUGH_DEEP  0x5a2e14
#define DOUGH_DARK  0x74411e
#define DOUGH       0x8f5528
#define DOUGH_LIT   0xb4742f
#define DOUGH_HI    0xd99a4a
#define CRUMB       0x4a2610
#define ICING       0xfff8ee
#define ICING_LIT   0xffffff
#define ICING_SHADE 0xe8d0da
#define ICING_DEEP  0xb99cc4
#define WAFFLE      0xe2a64c
#define WAFFLE_DARK 0xa8681f
#define WAFFLE_HI   0xf8d27a
#define IRON_DEEP   0x1c1822
#define IRON_DARK   0x2c2634
#define IRON        0x433b4e
#define IRON_LIT    0x655a72
#define IRON_HI     0x8a7e98
#define EMBER       0xff7a24
#define EMBER_LIT   0xffc15a

static int hash_range(uint32_t hash, int low, int high)
{
    return low + (int)(hash % (uint32_t)(high - low + 1));
}

/* The dough's tone at (px, py): staggered cookie bricks, the light falling from the upper right, a few darker crumbs and a few sugar grains. */
static uint32_t dough_pixel(int px, int py, int look, bool deep)
{
    const int course = py / 5;
    const int offset = (course & 1) ? 4 : 0;
    const bool mortar_row = py % 5 == 4;
    const bool mortar_col = (px + offset) % 8 == 7;
    if (mortar_row || mortar_col) {
        return deep ? DOUGH_DEEP : DOUGH_DARK;
    }
    const int in_brick_x = (px + offset) % 8;
    uint32_t rgb = deep ? DOUGH_DARK : DOUGH;
    if (py % 5 == 0 && !deep) {
        rgb = DOUGH_LIT;                                /* the top edge of each brick catches the light */
    }
    if (in_brick_x >= 5 && !deep) {
        rgb = DOUGH_LIT;                                /* ...and the right side of it (the light comes from the right) */
    }
    if (in_brick_x == 0 && py % 5 != 0) {
        rgb = deep ? DOUGH_DEEP : DOUGH_DARK;           /* the left is in shade */
    }
    const uint32_t h = hash2(px, py, (uint32_t)look * 7u + 0x6e1au);
    if (h % 11u == 0) {
        rgb = CRUMB;
    } else if (h % 29u == 0 && !deep) {
        rgb = DOUGH_HI;                                 /* a sugar grain */
    }
    return rgb;
}

static void paint_dough(SDL_Surface *s, int tx, int ty, int look, bool deep, int edges)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            paint_put(s, tx + px, ty + py, dough_pixel(px, py, look, deep), 255);
        }
    }
    for (int py = 0; py < TILE_SIZE; py++) {
        if (edges & TILE_EDGE_LEFT) {
            paint_put(s, tx, ty + py, OUTLINE, 255);
            paint_put(s, tx + 1, ty + py, DOUGH_DEEP, 255);
        }
        if (edges & TILE_EDGE_RIGHT) {
            paint_put(s, tx + TILE_SIZE - 1, ty + py, OUTLINE, 255);
            paint_put(s, tx + TILE_SIZE - 2, ty + py, DOUGH_HI, 255);
        }
    }
}

/* The ground's top: dough under a thick coat of white icing whose lower edge drips here and there. arg = look * 4 + edge flags. */
static void paint_ground_top(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 4;
    const int edges = arg % 4;
    paint_dough(s, tx, ty, look, false, edges);
    for (int px = 0; px < TILE_SIZE; px++) {
        const uint32_t h = hash2(px, look, 0x1c1du);
        int depth = 4 + (int)(h % 2u);                          /* the coat */
        if (h % 7u < 2u || ((px + look) % 5 == 0)) {
            depth += 2 + (int)((h >> 8) % 2u);                  /* a drip */
        }
        for (int py = 0; py < depth; py++) {
            const bool last = py == depth - 1;
            paint_put(s, tx + px, ty + py, py == 0 ? ICING_LIT : (last ? ICING_DEEP : (py >= depth - 2 ? ICING_SHADE : ICING)), 255);
        }
        paint_put(s, tx + px, ty + depth, OUTLINE, 255);        /* the ink under the icing */
    }
    if (edges & TILE_EDGE_LEFT) {
        paint_put(s, tx, ty, 0, 0);                             /* the end of the coat is rounded off */
    }
    if (edges & TILE_EDGE_RIGHT) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
    const uint32_t g = hash2(look, 5, 0x91a5u);                 /* a sugar sparkle on the icing */
    paint_put(s, tx + hash_range(g, 2, 13), ty + 1, ICING_LIT, 255);
}

/* The ground under the top: the same dough, darker, with no icing. */
static void paint_ground_deep(SDL_Surface *s, int tx, int ty, int arg)
{
    paint_dough(s, tx, ty, arg / 4, true, arg % 4);
}

/* ---- Gingerbread blocks: the houses ------------------------------------------------------------------- */

static const uint32_t k_gumdrop[3][3] = {   /* lit, base, shade */
    { 0xff8a9a, 0xe0324a, 0x8e1a34 },
    { 0xa6f0a0, 0x3cb85a, 0x1c6a3a },
    { 0xffe38a, 0xf0a828, 0xa05e10 }
};

/* A wall of gingerbread piped with icing round its edge and studded with a gumdrop in the middle: arg = look (gumdrop colour) * 2 + (open above: roof). */
static void paint_block(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg / 2;
    const bool roof = arg % 2 != 0;
    paint_dough(s, tx, ty, look + 3, false, 0);
    for (int i = 0; i < TILE_SIZE; i++) {                       /* the piping */
        paint_put(s, tx + i, ty + TILE_SIZE - 1, OUTLINE, 255);
        paint_put(s, tx + TILE_SIZE - 1, ty + i, OUTLINE, 255);
        paint_put(s, tx, ty + i, OUTLINE, 255);
        paint_put(s, tx + i, ty + TILE_SIZE - 2, DOUGH_DEEP, 255);
        paint_put(s, tx + 1, ty + i, ICING_SHADE, 255);
        paint_put(s, tx + TILE_SIZE - 2, ty + i, ICING, 255);
    }
    for (int i = 2; i < TILE_SIZE - 2; i++) {
        paint_put(s, tx + i, ty + 1, ICING, 255);
        paint_put(s, tx + i, ty + TILE_SIZE - 3, ICING_SHADE, 255);
    }
    paint_put(s, tx + 1, ty + 1, ICING_SHADE, 255);
    /* The gumdrop: a dome with a lit crown, a base tone and a shaded underside, ringed in ink. */
    for (int py = -3; py <= 3; py++) {
        for (int px = -4; px <= 4; px++) {
            if (px * px * 9 + py * py * 16 > 144) {
                continue;
            }
            const bool edge = (px * px * 9 + py * py * 16) > 100;
            const uint32_t tone = py > 1 ? k_gumdrop[look][2] : (px >= 1 && py <= -1 ? k_gumdrop[look][0] : k_gumdrop[look][1]);
            paint_put(s, tx + 8 + px, ty + 8 + py, edge ? rgb_mix(tone, OUTLINE, 55) : tone, 255);
        }
    }
    paint_put(s, tx + 9, ty + 6, ICING_LIT, 255);               /* the specular dot */
    if (roof) {
        for (int px = 0; px < TILE_SIZE; px++) {                /* the roof: a scalloped cap of icing on top */
            const int depth = 3 + (((px + look) / 2) % 2);
            for (int py = 0; py < depth; py++) {
                paint_put(s, tx + px, ty + py, py == 0 ? ICING_LIT : (py == depth - 1 ? ICING_DEEP : ICING), 255);
            }
            paint_put(s, tx + px, ty + depth, OUTLINE, 255);
        }
    }
}

/* ---- Sugar glass: breaks, sometimes hides coins ----------------------------------------------------------- */

static const uint32_t k_glass[3][4] = {     /* rim, lit, base, shade */
    { 0xfff2d0, 0xffd27a, 0xf0a030, 0xa65e10 },    /* amber */
    { 0xffe0ec, 0xff9cbc, 0xe2486f, 0x8a1e46 },    /* ruby */
    { 0xe6fff4, 0xa0f0cc, 0x38c08a, 0x14704e }     /* mint */
};

static void paint_glass(SDL_Surface *s, int tx, int ty, int look)
{
    const uint32_t *c = k_glass[look];
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const bool border = px == 0 || py == 0 || px == TILE_SIZE - 1 || py == TILE_SIZE - 1;
            uint32_t rgb = c[2];
            if (px + py < 11) {
                rgb = c[1];                                     /* a lit facet toward the light... */
            } else if (px + py > 19) {
                rgb = c[3];                                     /* ...and a shaded one */
            }
            if (px > 3 && px < 12 && py > 3 && py < 12 && (px + py) % 2 == 0 && px + py > 11 && px + py < 20) {
                rgb = rgb_mix(c[2], c[1], 50);                  /* dithered where the facets meet */
            }
            paint_put(s, tx + px, ty + py, border ? OUTLINE : rgb, 255);
        }
    }
    for (int i = 1; i < TILE_SIZE - 1; i++) {
        paint_put(s, tx + i, ty + 1, c[0], 255);                /* the rim of light, top and right */
        paint_put(s, tx + TILE_SIZE - 2, ty + i, c[1], 255);
    }
    for (int i = 0; i < 4; i++) {                               /* a glossy diagonal streak and a glint */
        paint_put(s, tx + 3 + i, ty + 8 - i, c[0], 255);
    }
    paint_put(s, tx + 5, ty + 4, 0xffffff, 255);
    paint_put(s, tx + 10, ty + 11, c[1], 255);
}

/* ---- The waffle ledge: a one-way platform, 6 rows thick, flush with the top of its tile ---------------------------- */

/* arg: 0 a left end, 1 a middle, 2 a right end. */
static void paint_waffle(SDL_Surface *s, int tx, int ty, int arg)
{
    for (int py = 0; py < 6; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            const bool grid = (px % 4 == 3) || (py % 3 == 2);
            uint32_t rgb = grid ? WAFFLE_DARK : WAFFLE;
            if (py == 0) {
                rgb = WAFFLE_HI;
            } else if (py == 5) {
                rgb = DOUGH_DARK;
            }
            const bool end = (arg == 0 && px == 0) || (arg == 2 && px == TILE_SIZE - 1);
            paint_put(s, tx + px, ty + py, end || py == 5 ? OUTLINE : rgb, 255);
        }
    }
    for (int px = 0; px < TILE_SIZE; px++) {
        paint_put(s, tx + px, ty + 6, OUTLINE, 255);
    }
    if (arg == 0) {
        paint_put(s, tx, ty, 0, 0);
    } else if (arg == 2) {
        paint_put(s, tx + TILE_SIZE - 1, ty, 0, 0);
    }
    paint_put(s, tx + 5, ty + 1, ICING_LIT, 255);               /* a sugar glint on the top */
}

/* ---- The licorice rope: arg 0 / 1 a stretch of it (the twist moves), 2 its top (hung from a hook) ----------------------------- */

static void paint_rope(SDL_Surface *s, int tx, int ty, int arg)
{
    for (int py = 0; py < TILE_SIZE; py++) {
        const int twist = (py + (arg == 1 ? 2 : 0)) / 2 % 2;     /* the strands cross every two rows */
        for (int i = 0; i < 4; i++) {
            const int px = 6 + i;
            const bool strand = ((i + twist) / 2) % 2 == 0;
            uint32_t rgb = strand ? 0x2a1830 : 0x5a3a64;
            if (i == 0 || i == 3) {
                rgb = OUTLINE;
            } else if (strand && py % 4 == 0) {
                rgb = 0xa07ab0;                                  /* a sheen on the twist */
            }
            paint_put(s, tx + px, ty + py, rgb, 255);
        }
    }
    if (arg == 2) {
        for (int py = 0; py < 3; py++) {                         /* the hook: a candy-striped peg the rope is hung from */
            for (int px = 3; px < 13; px++) {
                paint_put(s, tx + px, ty + py, (px + py) % 4 < 2 ? 0xe0324a : ICING, 255);
            }
        }
        for (int px = 3; px < 13; px++) {
            paint_put(s, tx + px, ty + 3, OUTLINE, 255);
        }
    }
}

/* ---- Iron: the foundry's plates (arg 0, 1 two looks; 2, 3 the same as the ceiling's lower row, with a glowing seam and a vent) ---- */

static void paint_iron(SDL_Surface *s, int tx, int ty, int arg)
{
    const int look = arg % 2;
    const bool lip = arg >= 2;
    for (int py = 0; py < TILE_SIZE; py++) {
        for (int px = 0; px < TILE_SIZE; px++) {
            uint32_t rgb = IRON;
            if (px + py < 8) {
                rgb = IRON_LIT;                                  /* the light comes from the upper right: the left sinks */
            } else if (px - py > 4) {
                rgb = IRON_LIT;
            } else if (px < 3) {
                rgb = IRON_DARK;
            }
            if (hash2(px, py, (uint32_t)arg * 5u + 0x1a07u) % 13u == 0) {
                rgb = IRON_DARK;
            }
            const bool border = px == 0 || px == TILE_SIZE - 1 || py == 0 || py == TILE_SIZE - 1;
            paint_put(s, tx + px, ty + py, border ? IRON_DEEP : rgb, 255);
        }
    }
    for (int i = 2; i < TILE_SIZE - 2; i += 11 - look * 2) {      /* rivets */
        paint_put(s, tx + i, ty + 2, IRON_HI, 255);
        paint_put(s, tx + i, ty + TILE_SIZE - 3, IRON_HI, 255);
        paint_put(s, tx + i + 1, ty + 3, IRON_DEEP, 255);
    }
    if (lip) {
        for (int px = 0; px < TILE_SIZE; px++) {                 /* the lowest row is lit from below by the foundry: a seam of ember */
            paint_put(s, tx + px, ty + TILE_SIZE - 3, ((px + look) % 4 < 2) ? EMBER : IRON_DEEP, 255);
            paint_put(s, tx + px, ty + TILE_SIZE - 2, ((px + look) % 4 < 2) ? EMBER_LIT : EMBER, 255);
            paint_put(s, tx + px, ty + TILE_SIZE - 1, IRON_DEEP, 255);
        }
    }
}

void village_tiles_sprites_define(SpriteDef *defs)
{
    for (int i = 0; i < VILLAGE_GROUND_LOOKS * 4; i++) {
        sprite_define(defs, SPRITE_VILLAGE_GROUND_0 + i, TILE_SIZE, TILE_SIZE, paint_ground_top, i);
        sprite_define(defs, SPRITE_VILLAGE_DEEP_0 + i, TILE_SIZE, TILE_SIZE, paint_ground_deep, i);
    }
    for (int i = 0; i < VILLAGE_BLOCK_LOOKS * 2; i++) {
        sprite_define(defs, SPRITE_VILLAGE_BLOCK_0 + i, TILE_SIZE, TILE_SIZE, paint_block, i);
    }
    for (int i = 0; i < VILLAGE_GLASS_LOOKS; i++) {
        sprite_define(defs, SPRITE_VILLAGE_GLASS_0 + i, TILE_SIZE, TILE_SIZE, paint_glass, i);
    }
    for (int i = 0; i < VILLAGE_WAFFLE_PIECES; i++) {
        sprite_define(defs, SPRITE_VILLAGE_WAFFLE_0 + i, TILE_SIZE, TILE_SIZE, paint_waffle, i);
    }
    for (int i = 0; i < VILLAGE_ROPE_PIECES; i++) {
        sprite_define(defs, SPRITE_VILLAGE_ROPE_0 + i, TILE_SIZE, TILE_SIZE, paint_rope, i);
    }
    for (int i = 0; i < VILLAGE_IRON_LOOKS * 2; i++) {
        sprite_define(defs, SPRITE_VILLAGE_IRON_0 + i, TILE_SIZE, TILE_SIZE, paint_iron, i);
    }
}
