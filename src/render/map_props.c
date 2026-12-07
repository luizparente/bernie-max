/*
 * map_props.[ch] - The landmarks and scenery of the world map, painted in code.
 */
#include "render/map_props.h"

#include <math.h>
#include <stdlib.h>

#include "render/paint.h"

/* ---- Colours: lit from the upper right, so every shape has a lit and a shaded side ---- */

#define SNOW_L  0xf6f9ffu
#define SNOW_M  0xcadbf6u
#define SNOW_D  0x9db2e0u
#define ROCK_L  0xb0b9cfu
#define ROCK_M  0x7d88a7u
#define ROCK_D  0x535d7eu
#define PINE_L  0x4db56fu
#define PINE_M  0x2f8d56u
#define PINE_D  0x1c5f3eu
#define WOOD_L  0xc4935au
#define WOOD_M  0x8d5d2fu
#define WOOD_D  0x59371fu
#define RED_L   0xf2493bu
#define RED_M   0xc82e31u
#define RED_D   0x8c1c2bu
#define GOLD    0xffd23fu
#define GOLD_D  0xc8922au
#define ICE_L   0xdcf3ffu
#define ICE_M   0x9ecff2u
#define ICE_D   0x5d93d2u
#define CRY_L   0xc6f7ffu
#define CRY_M   0x5fd1f6u
#define CRY_D   0x2e7fd1u
#define STONE_L 0xb4bcd3u
#define STONE_M 0x838eacu
#define STONE_D 0x586283u
#define DARK    0x0a0f28u
#define GLOW    0xffe27au
#define PURPLE_L 0x7a5c89u
#define PURPLE_M 0x553b66u
#define PURPLE_D 0x372543u
#define EMBER   0xff7a3au
#define SAIL    0xe9dab2u

/* ---- A pen on one prop's cell (the cell is the prop plus a one pixel margin for its outline) ---- */

typedef struct Pen {
    SDL_Surface *surface;
    int ox;
    int oy;
} Pen;

static void dot(Pen p, int x, int y, uint32_t rgb)
{
    paint_put(p.surface, p.ox + x, p.oy + y, rgb, 255);
}

static void box(Pen p, int x, int y, int w, int h, uint32_t rgb)
{
    paint_rect(p.surface, p.ox + x, p.oy + y, w, h, rgb, 255);
}

/* A horizontal run from x0 to x1 inclusive. */
static void run(Pen p, int x0, int x1, int y, uint32_t rgb)
{
    if (x1 >= x0) {
        box(p, x0, y, x1 - x0 + 1, 1, rgb);
    }
}

/* A triangle: apex at (cx, y0), `rows` tall, `half` wide either side at its base. The left side is shaded. */
static void tri(Pen p, int cx, int y0, int rows, int half, uint32_t lit, uint32_t shade)
{
    for (int i = 0; i < rows; i++) {
        const int w = rows > 1 ? (half * i + (rows - 1) / 2) / (rows - 1) : half;
        for (int x = cx - w; x <= cx + w; x++) {
            dot(p, x, y0 + i, x < cx ? shade : lit);
        }
    }
}

/* A filled ellipse in two tones: the part right of the centre lit. */
static void blob(Pen p, int cx, int cy, int rx, int ry, uint32_t lit, uint32_t shade)
{
    for (int y = cy - ry; y <= cy + ry; y++) {
        for (int x = cx - rx; x <= cx + rx; x++) {
            const float u = (float)(x - cx) / ((float)rx + 0.5f);
            const float v = (float)(y - cy) / ((float)ry + 0.5f);
            if (u * u + v * v <= 1.0f) {
                dot(p, x, y, (u - v) > -0.25f ? lit : shade);
            }
        }
    }
}

/* Ground-sitting dome: the top half of an ellipse standing on row `base`. */
static void dome(Pen p, int cx, int base, int rx, int ry, uint32_t lit, uint32_t shade)
{
    for (int y = base - ry; y <= base; y++) {
        for (int x = cx - rx; x <= cx + rx; x++) {
            const float u = (float)(x - cx) / ((float)rx + 0.5f);
            const float v = (float)(y - base) / ((float)ry + 0.5f);
            if (u * u + v * v <= 1.0f) {
                dot(p, x, y, (u - 0.6f * v) > -0.15f ? lit : shade);
            }
        }
    }
}

static uint32_t noise(int x, int y, uint32_t salt)
{
    return hash2(x, y, salt);
}

/* ---- Trees, hills, mountains ------------------------------------------------------- */

static void pine(Pen p, int iw, int ih, int tiers)
{
    const int cx = iw / 2;
    const int trunk = 2;
    const int body = ih - trunk;
    const int tier_h = body * 2 / (tiers + 1);
    const int step = (body - tier_h) / (tiers > 1 ? tiers - 1 : 1);
    for (int t = 0; t < tiers; t++) {
        const int top = t * step;
        const int half = cx * (t + 2) / (tiers + 1);
        tri(p, cx, top, tier_h, half > cx ? cx : half, PINE_L, PINE_D);
        for (int i = 1; i < tier_h; i += 2) {                /* a darker needle row down the middle */
            dot(p, cx, top + i, PINE_M);
        }
        dot(p, cx + 1, top + 1, SNOW_L);                     /* snow on the tier's lit shoulder */
        if (tier_h > 3) {
            run(p, cx + 1, cx + 2, top + 2, SNOW_M);
        }
    }
    box(p, cx, ih - trunk, 1, trunk, WOOD_D);
    dot(p, cx - 1, ih - 1, WOOD_D);
}

static void paint_pine_small(Pen p) { pine(p, 7, 11, 3); }

static void paint_pine_large(Pen p) { pine(p, 9, 15, 4); }

static void paint_mound(Pen p)
{
    dome(p, 5, 6, 5, 6, SNOW_L, SNOW_M);
    run(p, 1, 9, 6, SNOW_D);                                 /* the shaded foot */
    box(p, 3, 2, 1, 2, 0x1b2250);                            /* the eyes of a Super Mario World hill */
    box(p, 7, 2, 1, 2, 0x1b2250);
    dot(p, 3, 2, 0x5d6fb0);
    dot(p, 7, 2, 0x5d6fb0);
}

static void mountain(Pen p, int iw, int ih, uint32_t salt)
{
    const int half = (iw - 1) / 2;                           /* stays inside its own cell */
    const int cx = half;
    for (int y = 0; y < ih; y++) {
        const int w = ih > 1 ? (half * y + (ih - 1) / 2) / (ih - 1) : half;
        /* Where the snow stops: ragged, and lower toward the foot of the slopes. */
        for (int x = cx - w; x <= cx + w; x++) {
            const int line = ih * 2 / 5 + (int)(noise(x, 0, salt) % 3u) +
                             abs(x - cx) / 5;
            const bool snow = y < line;
            uint32_t rgb;
            if (x < cx) {
                rgb = snow ? SNOW_M : ROCK_D;
            } else {
                rgb = snow ? SNOW_L : ROCK_M;
            }
            /* Crags: a few darker streaks running down the lit face. */
            if (!snow && x >= cx && (noise(x, y / 3, salt + 1u) % 7u) == 0u) {
                rgb = ROCK_D;
            }
            if (!snow && x > cx + w / 2 && (noise(x, y, salt + 2u) % 5u) == 0u) {
                rgb = ROCK_L;
            }
            dot(p, x, y, rgb);
        }
    }
    run(p, cx - half, cx + half, ih - 1, ROCK_D);            /* the foot in shade */
}

static void paint_mountain_small(Pen p) { mountain(p, 20, 14, 11u); }

static void paint_mountain_large(Pen p) { mountain(p, 34, 24, 29u); }

static void paint_rocks(Pen p)
{
    dome(p, 2, 4, 2, 3, ROCK_L, ROCK_D);
    dome(p, 6, 4, 2, 2, ROCK_L, ROCK_M);
    dot(p, 2, 1, SNOW_L);
    dot(p, 3, 1, SNOW_L);
    dot(p, 6, 2, SNOW_L);
}

static void paint_crystal(Pen p)
{
    /* Three shards: a tall one in the middle, a pair leaning out. */
    static const struct { int x; int top; int w; } k_shards[3] = {
        { 0, 4, 3 }, { 5, 3, 3 }, { 2, 0, 3 } };
    for (int s = 0; s < 3; s++) {
        const int x = k_shards[s].x;
        const int top = k_shards[s].top;
        const int w = k_shards[s].w;
        for (int y = top; y < 10; y++) {
            const int in = y - top;
            const int half = in == 0 ? 0 : 1;
            for (int xx = x + 1 - half; xx <= x + 1 + half; xx++) {
                (void)w;
                dot(p, xx, y, xx < x + 1 ? CRY_D : (xx == x + 1 ? CRY_M : CRY_L));
            }
        }
        dot(p, x + 2, top + 2, 0xffffff);                   /* a glint */
    }
    run(p, 0, 7, 10, SNOW_M);
}

static void paint_present(Pen p)
{
    box(p, 0, 1, 6, 5, RED_M);
    box(p, 3, 1, 3, 5, RED_L);
    box(p, 0, 3, 6, 1, GOLD);
    box(p, 2, 1, 1, 5, GOLD);
    dot(p, 1, 0, GOLD);
    dot(p, 3, 0, GOLD);
}

static void paint_candy_pole(Pen p)
{
    for (int y = 1; y < 9; y++) {
        box(p, 0, y, 2, 1, (y / 2) % 2 == 0 ? RED_L : SNOW_L);
    }
    dot(p, 1, 0, RED_L);
    dot(p, 2, 0, SNOW_L);
    dot(p, 2, 1, RED_L);
}

/* ---- Stage landmarks ------------------------------------------------------------------- */

static void paint_cave(Pen p)
{
    dome(p, 9, 13, 9, 12, ROCK_L, ROCK_M);
    for (int x = 0; x < 19; x++) {                           /* its snow cap, ragged */
        const int depth = 3 + (int)(noise(x, 3, 5u) % 3u) - abs(x - 9) / 4;
        for (int y = 1; y < depth + 1; y++) {
            if (x >= 0 && x <= 18) {
                uint32_t rgb;
                int alpha = 0;
                if (paint_get(p.surface, p.ox + x, p.oy + y, &rgb, &alpha) && alpha != 0) {
                    dot(p, x, y, x < 9 ? SNOW_M : SNOW_L);     /* only where there is rock */
                }
            }
        }
    }
    box(p, 0, 13, 19, 1, ROCK_D);
    /* The mouth: an arch into the dark, with crystals glinting inside. */
    box(p, 6, 8, 7, 6, DARK);
    run(p, 7, 11, 7, DARK);
    run(p, 6, 12, 8, DARK);
    dot(p, 6, 7, ROCK_D);
    dot(p, 12, 7, ROCK_D);
    run(p, 5, 13, 6, ROCK_D);
    dot(p, 8, 11, CRY_M);
    dot(p, 10, 12, CRY_L);
    dot(p, 9, 10, CRY_D);
    box(p, 5, 8, 1, 6, ROCK_D);
    box(p, 13, 8, 1, 6, ROCK_D);
}

static void paint_house(Pen p)
{
    box(p, 1, 6, 10, 6, 0xd9ae74);                           /* the gingerbread walls */
    box(p, 1, 6, 4, 6, 0xb98a55);
    box(p, 1, 11, 10, 1, 0x8e6238);
    for (int x = 1; x < 11; x += 2) {                        /* icing along the foot */
        dot(p, x, 10, SNOW_L);
    }
    tri(p, 5, 0, 7, 6, 0xf4a0bb, 0xd9739a);                  /* a pink icing roof */
    for (int x = 0; x < 12; x += 2) {
        dot(p, x, 6, SNOW_L);                                /* its dripping icing */
        if (x + 1 < 12) {
            dot(p, x + 1, 7 - (int)(noise(x, 1, 3u) % 2u), SNOW_L);
        }
    }
    dot(p, 5, 0, RED_L);                                     /* a gumdrop on top */
    box(p, 8, 8, 2, 2, GLOW);                                /* a lit window */
    box(p, 3, 8, 3, 4, RED_D);                               /* the door */
    dot(p, 5, 10, GOLD);
}

static void paint_workshop(Pen p)
{
    box(p, 1, 8, 17, 8, 0xc66a3d);                           /* red-brown walls */
    box(p, 1, 8, 6, 8, 0xa04f31);
    for (int y = 10; y < 16; y += 2) {
        run(p, 1, 17, y, 0x8c4029);                          /* brick courses */
    }
    box(p, 13, 0, 3, 8, STONE_M);                            /* the chimney, with a cap */
    box(p, 12, 0, 5, 1, STONE_L);
    box(p, 13, 1, 1, 7, 0x5d6685);
    for (int i = 0; i < 6; i++) {                            /* a green roof, deep in snow */
        run(p, 0 + i / 2, 18 - i / 2, 3 + i, i % 2 == 0 ? PINE_L : PINE_M);
    }
    run(p, 3, 15, 3, SNOW_L);
    run(p, 2, 8, 4, SNOW_M);
    box(p, 3, 10, 3, 3, GLOW);                               /* windows */
    box(p, 12, 10, 3, 3, GLOW);
    dot(p, 4, 11, WOOD_D);
    dot(p, 13, 11, WOOD_D);
    box(p, 8, 11, 4, 5, WOOD_M);                             /* the door */
    dot(p, 10, 13, GOLD);
    dot(p, 9, 2, GOLD);                                      /* a star over the gable */
}

static void paint_wreck(Pen p)
{
    /* Ice heaped round the foot. */
    blob(p, 4, 12, 4, 2, ICE_L, ICE_M);
    blob(p, 17, 12, 4, 2, ICE_L, ICE_M);
    /* The hull, bow up on the left, listing. */
    for (int x = 2; x < 20; x++) {
        const int bow = x < 6 ? (6 - x) : 0;
        const int top = 8 - bow;
        for (int y = top; y <= 12 - (x > 15 ? (x - 15) / 2 : 0); y++) {
            dot(p, x, y, (y - top) % 2 == 0 ? WOOD_M : WOOD_D);
        }
        dot(p, x, top, WOOD_L);
    }
    for (int x = 4; x < 19; x += 3) {
        dot(p, x, 10, 0x2c1a0e);                             /* portholes */
    }
    box(p, 10, 0, 1, 9, WOOD_D);                             /* the broken mast */
    box(p, 8, 1, 5, 1, WOOD_M);
    for (int i = 0; i < 5; i++) {                            /* a torn sail */
        run(p, 11, 15 - i / 2, 2 + i, i % 2 == 0 ? SAIL : 0xc9b88a);
    }
    dot(p, 15, 4, SAIL);
    run(p, 9, 11, 0, SNOW_L);
}

static void paint_mine(Pen p)
{
    dome(p, 7, 11, 7, 10, ROCK_L, ROCK_M);
    box(p, 0, 11, 15, 1, ROCK_D);
    run(p, 3, 11, 1, SNOW_L);
    run(p, 1, 5, 2, SNOW_M);
    box(p, 4, 5, 7, 7, DARK);                                /* the opening, framed in timber */
    box(p, 3, 4, 1, 8, WOOD_M);
    box(p, 11, 4, 1, 8, WOOD_L);
    box(p, 3, 3, 9, 2, WOOD_L);
    run(p, 3, 11, 5, WOOD_D);
    dot(p, 7, 6, GLOW);                                      /* a lantern */
    dot(p, 7, 5, WOOD_D);
    for (int y = 10; y < 12; y++) {                          /* rails running out of it */
        dot(p, 5, y, STONE_L);
        dot(p, 9, y, STONE_L);
    }
}

static void paint_glacier(Pen p)
{
    for (int x = 0; x < 16; x++) {
        const int top = 10 - (x * 9) / 15;
        for (int y = top; y < 11; y++) {
            const int depth = y - top;
            dot(p, x, y, depth == 0 ? ICE_L : (depth < 3 ? ICE_M : (depth < 6 ? ICE_D : 0x4271b0)));
        }
    }
    for (int x = 2; x < 16; x += 4) {                        /* crevasses */
        const int top = 10 - (x * 9) / 15;
        dot(p, x, top + 3, 0x3a5f9c);
        dot(p, x, top + 4, 0x3a5f9c);
    }
    dot(p, 12, 2, 0xffffff);
    dot(p, 6, 6, 0xffffff);
    run(p, 0, 15, 10, ICE_D);
}

static void paint_barn(Pen p)
{
    for (int i = 0; i < 6; i++) {                            /* a gambrel roof */
        const int in = i < 3 ? 4 - i * 1 : 2 - (i - 3);
        run(p, in - (i > 2 ? 0 : 0), 14 - in, i, i < 3 ? RED_D : RED_M);
    }
    run(p, 3, 11, 0, SNOW_L);
    run(p, 2, 6, 1, SNOW_M);
    box(p, 1, 6, 13, 7, RED_M);                              /* walls */
    box(p, 1, 6, 4, 7, RED_D);
    box(p, 4, 7, 7, 6, SNOW_M);                              /* the big door with its X */
    box(p, 4, 7, 7, 1, SNOW_L);
    for (int i = 0; i < 5; i++) {
        dot(p, 5 + i, 8 + i, RED_D);
        dot(p, 9 - i, 8 + i, RED_D);
    }
    box(p, 6, 3, 3, 2, GLOW);                                /* the hayloft window */
}

static void crenellate(Pen p, int x0, int x1, int y, uint32_t lit, uint32_t shade)
{
    for (int x = x0; x <= x1; x++) {
        if (((x - x0) & 1) == 0) {
            dot(p, x, y, x < (x0 + x1) / 2 ? shade : lit);
            dot(p, x, y + 1, x < (x0 + x1) / 2 ? shade : lit);
        }
    }
}

static void stone_block(Pen p, int x, int y, int w, int h, uint32_t lit, uint32_t shade,
                        uint32_t seam)
{
    box(p, x, y, w, h, lit);
    box(p, x, y, (w + 1) / 2, h, shade);
    for (int row = 2; row < h; row += 3) {
        run(p, x, x + w - 1, y + row, seam);
    }
}

static void paint_fort(Pen p)
{
    stone_block(p, 4, 9, 14, 10, STONE_L, STONE_M, 0x657098);   /* the wall between the towers */
    crenellate(p, 4, 17, 7, STONE_L, STONE_M);
    stone_block(p, 0, 4, 6, 15, STONE_L, STONE_M, 0x657098);    /* two towers */
    stone_block(p, 16, 4, 6, 15, STONE_L, STONE_M, 0x657098);
    crenellate(p, 0, 5, 2, STONE_L, STONE_M);
    crenellate(p, 16, 21, 2, STONE_L, STONE_M);
    box(p, 8, 12, 6, 7, DARK);                               /* the gate */
    run(p, 9, 12, 11, DARK);
    for (int x = 9; x < 13; x += 2) {
        box(p, x, 12, 1, 7, 0x3a3f58);                       /* the portcullis */
    }
    box(p, 19, 0, 1, 3, WOOD_D);                             /* the flag */
    box(p, 20, 0, 3, 2, RED_L);
    dot(p, 2, 8, GLOW);
    dot(p, 18, 8, GLOW);
    run(p, 0, 21, 18, STONE_D);
    run(p, 1, 3, 3, SNOW_L);
}

static void paint_falls(Pen p)
{
    /* A cliff with a waterfall frozen where it fell: pale ice in long strands, a pool at its foot. */
    box(p, 0, 0, 14, 14, ROCK_M);
    box(p, 0, 0, 4, 14, ROCK_D);
    box(p, 10, 0, 4, 14, ROCK_L);
    for (int y = 3; y < 14; y += 3) {
        run(p, 0, 3, y, 0x434c6b);                           /* strata */
        run(p, 10, 13, y, ROCK_M);
    }
    run(p, 0, 13, 0, SNOW_M);                                /* snow on the lip */
    run(p, 6, 13, 0, SNOW_L);
    dot(p, 2, 1, SNOW_M);
    for (int y = 1; y < 15; y++) {                           /* the strands of ice */
        box(p, 4, y, 6, 1, 0xa9d9f7);
        dot(p, 4, y, ICE_D);
        dot(p, 9, y, ICE_M);
        dot(p, 6, y, 0xe6f7ff);
        if ((y & 1) == 0) {
            dot(p, 7, y, 0xffffff);
        }
    }
    dot(p, 4, 15, ICE_M);                                    /* icicles hanging into the pool */
    dot(p, 6, 15, ICE_L);
    dot(p, 8, 15, ICE_M);
    dot(p, 6, 14, ICE_L);
    blob(p, 7, 16, 6, 1, ICE_L, ICE_M);
}

static void paint_clocktower(Pen p)
{
    tri(p, 5, 0, 5, 3, RED_L, RED_D);                        /* the pointed roof */
    dot(p, 5, 0, GOLD);
    box(p, 2, 5, 6, 3, STONE_M);                             /* the belfry, with an opening */
    box(p, 2, 5, 2, 3, STONE_D);
    dot(p, 5, 6, DARK);
    dot(p, 5, 7, DARK);
    stone_block(p, 1, 8, 8, 14, STONE_L, STONE_M, 0x657098);
    blob(p, 5, 12, 3, 3, SNOW_L, SNOW_M);                    /* the clock face */
    dot(p, 5, 9, STONE_D);
    dot(p, 5, 15, STONE_D);
    dot(p, 2, 12, STONE_D);
    dot(p, 8, 12, STONE_D);
    box(p, 5, 10, 1, 3, 0x2c2a48);                           /* the hands */
    box(p, 5, 12, 2, 1, 0x2c2a48);
    dot(p, 5, 12, GOLD);
    box(p, 4, 17, 3, 5, DARK);
    run(p, 1, 8, 21, STONE_D);
}

static void paint_spring(Pen p)
{
    blob(p, 8, 5, 8, 4, SNOW_L, SNOW_M);                     /* the snow bank round it */
    blob(p, 8, 5, 6, 3, 0x3ed9e6, 0x2aa7c8);                 /* the warm water */
    run(p, 5, 9, 4, 0x92f3f5);
    dot(p, 11, 5, 0xe8ffff);
    dot(p, 4, 6, 0xe8ffff);
    dot(p, 1, 3, ROCK_M);
    dot(p, 15, 6, ROCK_M);
    dot(p, 14, 2, ROCK_L);
}

static void tower_cap(Pen p, int cx, int y0, int rows, int half, uint32_t lit, uint32_t shade)
{
    tri(p, cx, y0, rows, half, lit, shade);
    dot(p, cx, y0, 0xffffff);
}

static void paint_palace(Pen p)
{
    stone_block(p, 6, 8, 10, 14, ICE_L, ICE_M, ICE_D);       /* the middle tower and its spire */
    tower_cap(p, 11, 0, 8, 5, ICE_L, ICE_M);
    stone_block(p, 0, 12, 6, 10, ICE_L, ICE_M, ICE_D);       /* the two lower ones */
    stone_block(p, 16, 12, 6, 10, ICE_L, ICE_M, ICE_D);
    tower_cap(p, 3, 5, 7, 3, ICE_L, ICE_M);
    tower_cap(p, 19, 5, 7, 3, ICE_L, ICE_M);
    box(p, 9, 15, 4, 7, 0x26346e);                           /* the gate, with a gold arch */
    run(p, 9, 12, 14, GOLD);
    box(p, 10, 17, 2, 5, 0x4f6fd0);
    dot(p, 10, 11, 0x6ac8ff);
    dot(p, 12, 11, 0x6ac8ff);
    dot(p, 2, 15, 0x6ac8ff);
    dot(p, 19, 15, 0x6ac8ff);
    dot(p, 11, 5, 0xffffff);
    dot(p, 4, 12, 0xffffff);
    dot(p, 14, 10, 0xffffff);
}

static void paint_cloud(Pen p)
{
    blob(p, 4, 4, 4, 3, SNOW_L, SNOW_M);
    blob(p, 9, 3, 4, 3, SNOW_L, SNOW_M);
    blob(p, 14, 4, 3, 3, SNOW_L, SNOW_M);
    run(p, 1, 16, 6, SNOW_M);
    run(p, 2, 15, 7, SNOW_D);
}

static void paint_dead_tree(Pen p)
{
    box(p, 4, 5, 1, 8, WOOD_D);
    dot(p, 3, 12, WOOD_D);
    dot(p, 5, 12, WOOD_D);
    dot(p, 3, 8, WOOD_D);                                    /* the left branch */
    dot(p, 2, 7, WOOD_D);
    dot(p, 1, 5, WOOD_D);
    dot(p, 2, 6, WOOD_D);
    dot(p, 5, 6, WOOD_D);                                    /* the right one, with a twig */
    dot(p, 6, 5, WOOD_D);
    dot(p, 6, 3, WOOD_D);
    dot(p, 7, 2, WOOD_D);
    dot(p, 6, 4, WOOD_D);
    dot(p, 4, 4, WOOD_D);
    dot(p, 4, 3, WOOD_D);
    dot(p, 7, 2, SNOW_L);
    dot(p, 1, 5, SNOW_L);
    dot(p, 4, 3, SNOW_M);
}

static void paint_grave(Pen p)
{
    box(p, 0, 2, 5, 4, ROCK_L);
    box(p, 0, 2, 2, 4, ROCK_M);
    run(p, 1, 3, 1, ROCK_L);
    dot(p, 2, 0, ROCK_L);
    run(p, 2, 3, 0, ROCK_L);
    box(p, 3, 2, 1, 3, ROCK_D);
    dot(p, 2, 3, ROCK_D);
    dot(p, 4, 3, ROCK_D);
    run(p, 0, 6, 6, SNOW_M);
}

static void paint_keep(Pen p)
{
    stone_block(p, 7, 9, 10, 15, PURPLE_L, PURPLE_M, PURPLE_D);   /* the keep */
    stone_block(p, 0, 13, 7, 11, PURPLE_L, PURPLE_M, PURPLE_D);    /* two towers */
    stone_block(p, 17, 13, 7, 11, PURPLE_L, PURPLE_M, PURPLE_D);
    tri(p, 11, 0, 9, 5, 0x8a2236, 0x5e1426);                       /* spires, dark red */
    tri(p, 3, 7, 7, 4, 0x8a2236, 0x5e1426);
    tri(p, 20, 7, 7, 4, 0x8a2236, 0x5e1426);
    dot(p, 11, 0, GOLD);                                           /* horns */
    dot(p, 6, 8, PURPLE_L);
    dot(p, 0, 12, PURPLE_L);
    dot(p, 23, 12, PURPLE_L);
    box(p, 9, 18, 6, 6, DARK);                                     /* the gate, glowing red inside */
    run(p, 10, 13, 17, DARK);
    run(p, 10, 13, 22, EMBER);
    run(p, 11, 12, 21, 0xff3a2a);
    box(p, 10, 12, 1, 2, EMBER);                                   /* windows */
    box(p, 13, 12, 1, 2, EMBER);
    box(p, 2, 16, 1, 2, EMBER);
    box(p, 21, 16, 1, 2, EMBER);
    dot(p, 8, 19, EMBER);                                          /* torches either side */
    dot(p, 15, 19, EMBER);
    run(p, 0, 23, 23, PURPLE_D);
}

static void paint_tower(Pen p)
{
    dome(p, 7, 29, 7, 6, SNOW_L, SNOW_M);                          /* the snowy hill it stands on */
    run(p, 0, 14, 29, SNOW_D);
    stone_block(p, 4, 11, 7, 16, STONE_L, STONE_M, 0x657098);      /* the tower */
    box(p, 5, 14, 5, 6, DARK);                                     /* a barred window, lit gold */
    box(p, 6, 15, 3, 4, GLOW);
    for (int x = 6; x < 9; x++) {
        dot(p, x, 16, DARK);
        dot(p, x, 18, DARK);
    }
    box(p, 7, 15, 1, 4, DARK);
    box(p, 6, 22, 3, 5, WOOD_M);                                   /* a small door */
    /* The roof is Santa's hat: a red cone with a white fur band and a pom-pom. */
    tri(p, 7, 2, 9, 5, RED_L, RED_M);
    run(p, 2, 12, 10, SNOW_L);
    run(p, 3, 11, 11, SNOW_M);
    dot(p, 7, 1, 0xffffff);
    dot(p, 6, 1, SNOW_L);
    dot(p, 8, 1, SNOW_L);
    dot(p, 7, 0, SNOW_L);
}

/* ---- Markers ------------------------------------------------------------------------------- */

/* A flat round marker with a thick rim, like Super Mario World's level dots. */
static void dot_marker(Pen p, uint32_t face_lit, uint32_t face_shade, uint32_t rim_lit,
                       uint32_t rim_shade)
{
    blob(p, 7, 5, 6, 3, rim_lit, rim_shade);
    blob(p, 7, 3, 6, 3, face_lit, face_shade);
    dot(p, 10, 1, 0xffffff);
    dot(p, 11, 2, 0xffffff);
    dot(p, 9, 1, rgb_mix(face_lit, 0xffffff, 140));
}

static void paint_dot_gold(Pen p) { dot_marker(p, 0xffdc55, 0xf2b92c, 0xc8922a, 0x9a6a1c); }

static void paint_dot_green(Pen p) { dot_marker(p, 0x66e592, 0x38bc66, 0x258d48, 0x186b35); }

static void paint_dot_grey(Pen p) { dot_marker(p, 0xcbd3e6, 0xa8b2cc, 0x7f8aa9, 0x606a89); }

static void paint_dot_locked(Pen p) { dot_marker(p, 0x818bad, 0x6e7898, 0x525b7d, 0x404868); }

static void paint_flag(Pen p)
{
    box(p, 0, 0, 1, 10, 0xfff6e9);                           /* the pole */
    box(p, 1, 0, 5, 4, RED_L);                               /* the flag */
    box(p, 1, 0, 2, 4, RED_M);
    dot(p, 5, 0, RED_M);
    dot(p, 5, 3, RED_M);
    dot(p, 6, 1, RED_L);
    dot(p, 6, 2, RED_L);
    dot(p, 0, 0, GOLD);
}

/* ---- The table ------------------------------------------------------------------------------ */

typedef void (*PropPainter)(Pen pen);

static const struct { int w; int h; PropPainter paint; } k_props[MAP_PROP_COUNT] = {
    [MAP_PROP_PINE_SMALL] = { 7, 11, paint_pine_small },
    [MAP_PROP_PINE_LARGE] = { 9, 15, paint_pine_large },
    [MAP_PROP_MOUND] = { 11, 7, paint_mound },
    [MAP_PROP_MOUNTAIN_SMALL] = { 20, 14, paint_mountain_small },
    [MAP_PROP_MOUNTAIN_LARGE] = { 34, 24, paint_mountain_large },
    [MAP_PROP_ROCKS] = { 8, 5, paint_rocks },
    [MAP_PROP_CRYSTAL] = { 8, 11, paint_crystal },
    [MAP_PROP_PRESENT] = { 6, 6, paint_present },
    [MAP_PROP_CANDY_POLE] = { 3, 9, paint_candy_pole },
    [MAP_PROP_CAVE] = { 19, 14, paint_cave },
    [MAP_PROP_HOUSE] = { 12, 12, paint_house },
    [MAP_PROP_WORKSHOP] = { 19, 16, paint_workshop },
    [MAP_PROP_WRECK] = { 22, 15, paint_wreck },
    [MAP_PROP_MINE] = { 15, 12, paint_mine },
    [MAP_PROP_GLACIER] = { 16, 11, paint_glacier },
    [MAP_PROP_BARN] = { 15, 13, paint_barn },
    [MAP_PROP_FORT] = { 22, 19, paint_fort },
    [MAP_PROP_FALLS] = { 14, 17, paint_falls },
    [MAP_PROP_CLOCKTOWER] = { 10, 22, paint_clocktower },
    [MAP_PROP_SPRING] = { 17, 9, paint_spring },
    [MAP_PROP_PALACE] = { 22, 22, paint_palace },
    [MAP_PROP_CLOUD] = { 18, 8, paint_cloud },
    [MAP_PROP_DEAD_TREE] = { 9, 13, paint_dead_tree },
    [MAP_PROP_GRAVE] = { 7, 7, paint_grave },
    [MAP_PROP_KEEP] = { 24, 24, paint_keep },
    [MAP_PROP_TOWER] = { 15, 30, paint_tower },
    [MAP_PROP_DOT_GOLD] = { 14, 9, paint_dot_gold },
    [MAP_PROP_DOT_GREEN] = { 14, 9, paint_dot_green },
    [MAP_PROP_DOT_GREY] = { 14, 9, paint_dot_grey },
    [MAP_PROP_DOT_LOCKED] = { 14, 9, paint_dot_locked },
    [MAP_PROP_FLAG] = { 7, 10, paint_flag },
};

int map_props_layout(MapPropRect rects[MAP_PROP_COUNT])
{
    int x = 0;
    int y = 0;
    int row_h = 0;
    for (int i = 0; i < MAP_PROP_COUNT; i++) {
        const int w = k_props[i].w + 2;                 /* one pixel of margin all round */
        const int h = k_props[i].h + 2;
        if (x + w > MAP_PROPS_ATLAS_W) {
            x = 0;
            y += row_h;
            row_h = 0;
        }
        rects[i] = (MapPropRect){ x, y, w, h };
        x += w;
        row_h = h > row_h ? h : row_h;
    }
    return y + row_h;
}

#define OUTLINE_INK 0x0b1232u

/*
 * The outline: every empty pixel touching a painted one (not diagonally) takes a
 * very dark shade of what it touches, so each prop is drawn round in its own
 * colours instead of one flat black.
 */
static void outline(SDL_Surface *s, MapPropRect r)
{
    /* Read the cell first: an outline pixel must not count as paint for its neighbours. */
    enum { CELL_MAX_W = 40, CELL_MAX_H = 40 };
    uint32_t colour[CELL_MAX_H][CELL_MAX_W];
    bool painted[CELL_MAX_H][CELL_MAX_W];
    if (r.w > CELL_MAX_W || r.h > CELL_MAX_H) {
        return;
    }
    for (int y = 0; y < r.h; y++) {
        for (int x = 0; x < r.w; x++) {
            int alpha = 0;
            colour[y][x] = 0;
            painted[y][x] = paint_get(s, r.x + x, r.y + y, &colour[y][x], &alpha) && alpha != 0;
        }
    }
    static const int k_dx[4] = { 0, 1, 0, -1 };
    static const int k_dy[4] = { -1, 0, 1, 0 };
    for (int y = 0; y < r.h; y++) {
        for (int x = 0; x < r.w; x++) {
            if (painted[y][x]) {
                continue;
            }
            int sr = 0;
            int sg = 0;
            int sb = 0;
            int n = 0;
            for (int d = 0; d < 4; d++) {
                const int nx = x + k_dx[d];
                const int ny = y + k_dy[d];
                if (nx < 0 || ny < 0 || nx >= r.w || ny >= r.h || !painted[ny][nx]) {
                    continue;
                }
                sr += rgb_r(colour[ny][nx]);
                sg += rgb_g(colour[ny][nx]);
                sb += rgb_b(colour[ny][nx]);
                n++;
            }
            if (n > 0) {
                const uint32_t avg = ((uint32_t)(sr / n) << 16) | ((uint32_t)(sg / n) << 8) |
                                     (uint32_t)(sb / n);
                paint_put(s, r.x + x, r.y + y, rgb_mix(avg, OUTLINE_INK, 200), 255);
            }
        }
    }
}

void map_props_paint(SDL_Surface *surface, const MapPropRect rects[MAP_PROP_COUNT])
{
    for (int i = 0; i < MAP_PROP_COUNT; i++) {
        const Pen pen = { surface, rects[i].x + 1, rects[i].y + 1 };
        k_props[i].paint(pen);
        outline(surface, rects[i]);
    }
}
