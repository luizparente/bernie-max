/*
 * draw_tombs.[ch] - See draw_tombs.h. Cold blue-grey stone lit by the moon from the upper left, with a cap of frost.
 */
#include "render/draw_tombs.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_toon.h"
#include "render/draw_util.h"
#include "render/paint.h"

#define OUTLINE 0x0e0c1c
#define RIM 110
#define STONE 0x66719a
#define STONE_DEEP 0x454d72
#define STONE_LIT 0x8c98c0
#define MOSS 0x4c6c58
#define WOOD 0x2e2434
#define BONE 0xc8c4d4

#define P(x, y) toon_pt((x), (y))

static const ToonStance k_plain = { 1, 1.0f, 1.0f, 0.0f };

static void plinth(float half)
{
    toon_limb(P(-half, -2.0f), P(half, -2.0f), 2.4f, 2.4f, STONE_DEEP, TOON_ROUND, TOON_NEW);
}

static void crack(float x, float y)
{
    toon_limb(P(x, y), P(x + 3.0f, y + 4.0f), 0.5f, 0.5f, OUTLINE, TOON_FLAT, TOON_NEW);
    toon_limb(P(x + 3.0f, y + 4.0f), P(x + 2.0f, y + 8.0f), 0.5f, 0.5f, OUTLINE, TOON_FLAT, TOON_JOIN);
}

/* An arched slab with lines of lettering. */
static void slab(float half, float tall)
{
    const ToonPt body[] = { P(-half, 0.0f), P(half, 0.0f), P(half, -tall + half), P(-half, -tall + half) };
    toon_ellipse(P(0.0f, -tall + half), half, half, 0.0f, STONE, TOON_ROUND, TOON_NEW);
    toon_poly(body, 4, STONE, TOON_ROUND, TOON_JOIN);
    for (int i = 0; i < 3; i++) {
        const float y = -tall + half + 2.0f + (float)i * 4.0f;
        toon_limb(P(-half + 3.0f, y), P(half - 3.0f - (float)(i * 2 % 3), y), 0.5f, 0.5f, STONE_DEEP, TOON_FLAT, TOON_NEW);
    }
}

void draw_tomb(SDL_Renderer *renderer, TombKind kind, int x, int y)
{
    ToonStance stance = k_plain;
    if (kind == TOMB_LEANING) {
        stance.turn = -0.2f;
    }
    toon_begin(40, 18.0f, stance);
    switch (kind) {
    case TOMB_CROSS:
        toon_limb(P(0.0f, -2.0f), P(0.0f, -30.0f), 3.2f, 3.0f, STONE, TOON_ROUND, TOON_NEW);
        toon_limb(P(-9.0f, -22.0f), P(9.0f, -22.0f), 3.0f, 3.0f, STONE, TOON_ROUND, TOON_JOIN);
        toon_ball(P(0.0f, -22.0f), 2.2f, STONE_DEEP, TOON_NEW);
        plinth(8.0f);
        break;
    case TOMB_OBELISK: {
        const ToonPt shaft[] = { P(-6.0f, -3.0f), P(6.0f, -3.0f), P(3.6f, -34.0f), P(0.0f, -40.0f), P(-3.6f, -34.0f) };
        toon_poly(shaft, 5, STONE, TOON_ROUND, TOON_NEW);
        toon_limb(P(-4.0f, -10.0f), P(4.0f, -10.0f), 1.0f, 1.0f, STONE_LIT, TOON_FLAT, TOON_NEW);
        toon_ball(P(0.0f, -26.0f), 1.6f, STONE_DEEP, TOON_NEW);
        plinth(9.0f);
        break;
    }
    case TOMB_BROKEN: {
        const ToonPt stump[] = { P(-9.0f, 0.0f), P(9.0f, 0.0f), P(9.0f, -14.0f), P(4.0f, -11.0f), P(0.0f, -16.0f), P(-4.0f, -12.0f), P(-9.0f, -18.0f) };
        toon_poly(stump, 7, STONE, TOON_ROUND, TOON_NEW);
        const ToonPt fallen[] = { P(7.0f, 0.0f), P(20.0f, 0.0f), P(18.0f, -8.0f), P(11.0f, -6.0f) };
        toon_poly(fallen, 4, STONE_DEEP, TOON_ROUND, TOON_NEW);
        crack(-5.0f, -10.0f);
        break;
    }
    case TOMB_ANGEL:
        for (int side = -1; side <= 1; side += 2) {                 /* her wings, half spread: a full shape with its feathers cut */
            const float s = (float)side;
            const ToonPt wing[] = { P(2.0f * s, -26.0f), P(8.0f * s, -35.0f), P(15.0f * s, -37.0f), P(16.0f * s, -28.0f), P(13.0f * s, -26.0f), P(14.0f * s, -21.0f), P(10.0f * s, -20.0f),
                                    P(10.0f * s, -15.0f), P(6.0f * s, -15.0f), P(2.0f * s, -18.0f) };
            toon_poly(wing, 10, STONE_DEEP, TOON_ROUND, TOON_NEW);
            toon_limb(P(6.0f * s, -28.0f), P(14.0f * s, -34.0f), 0.5f, 0.5f, STONE_LIT, TOON_FLAT, TOON_JOIN);
            toon_limb(P(6.0f * s, -24.0f), P(12.0f * s, -27.0f), 0.5f, 0.5f, STONE_LIT, TOON_FLAT, TOON_JOIN);
        }
        toon_limb(P(0.0f, -11.0f), P(0.0f, -24.0f), 6.5f, 3.6f, STONE, TOON_ROUND, TOON_NEW);
        toon_ball(P(1.0f, -30.0f), 4.2f, STONE, TOON_NEW);                                                                                          /* head bowed */
        toon_curve(P(-2.0f, -33.0f), P(-7.0f, -30.0f), P(-5.0f, -26.0f), P(-5.0f, -22.0f), 2.2f, 0.8f, STONE_LIT, TOON_ROUND, TOON_NEW);
        toon_limb(P(-2.0f, -22.0f), P(4.0f, -25.0f), 1.6f, 1.4f, STONE_LIT, TOON_ROUND, TOON_NEW);                                                   /* hands to her face */
        {
            const ToonPt base[] = { P(-8.0f, 0.0f), P(8.0f, 0.0f), P(7.0f, -10.0f), P(-7.0f, -10.0f) };
            toon_poly(base, 4, STONE_DEEP, TOON_ROUND, TOON_NEW);
        }
        plinth(10.0f);
        break;
    case TOMB_BONES:
        toon_ellipse(P(0.0f, 0.0f), 16.0f, 2.6f, 0.0f, 0x3c2c3c, TOON_ROUND, TOON_NEW);
        for (int i = 0; i < 4; i++) {
            const float at = -10.0f + 5.0f * (float)i;
            toon_curve(P(at, -1.0f), P(at - 1.0f, -10.0f + (float)i), P(at + 4.0f, -11.0f + (float)i), P(at + 5.0f, -6.0f + (float)i), 1.1f, 0.6f, BONE, TOON_ROUND, TOON_NEW);
        }
        toon_ellipse(P(13.0f, -5.0f), 4.6f, 4.2f, 0.0f, BONE, TOON_ROUND, TOON_NEW);
        toon_ball(P(13.0f, -5.5f), 1.3f, OUTLINE, TOON_JOIN);
        toon_ball(P(16.2f, -5.5f), 1.0f, OUTLINE, TOON_JOIN);
        break;
    case TOMB_LEANING:
        slab(7.0f, 24.0f);
        crack(2.0f, -22.0f);
        break;
    case TOMB_ROUNDED:
    case TOMB_KINDS:
    default:
        slab(10.0f, 27.0f);
        plinth(12.0f);
        break;
    }
    if (kind != TOMB_BONES) {
        toon_ellipse(P(-6.0f, -1.5f), 5.0f, 1.8f, 0.0f, MOSS, TOON_ROUND, TOON_NEW);            /* weeds at its foot */
    }
    toon_end(renderer, x, y, OUTLINE, RIM);
}

static void block(SDL_Renderer *renderer, uint32_t rgb, int x, int y, int w, int h)
{
    for (int row = 0; row < h; row++) {
        fill_row(renderer, x, y + row, w, rgb);
    }
}

void draw_mausoleum(SDL_Renderer *renderer, int x, int y, float time)
{
    block(renderer, OUTLINE, x - 37, y - 6, 74, 6);
    block(renderer, 0x353c60, x - 36, y - 5, 72, 5);
    block(renderer, OUTLINE, x - 31, y - 52, 62, 47);
    block(renderer, 0x404a70, x - 30, y - 51, 60, 45);
    for (int i = 0; i < 4; i++) {                           /* the columns */
        static const int k_col[4] = { -28, -17, 11, 22 };
        block(renderer, OUTLINE, x + k_col[i] - 1, y - 49, 8, 43);
        block(renderer, 0x66719a, x + k_col[i], y - 49, 6, 43);
        block(renderer, 0x8c98c0, x + k_col[i], y - 49, 2, 43);
    }
    const float glow = 0.5f + 0.5f * sinf(time * 1.7f);
    block(renderer, OUTLINE, x - 10, y - 40, 20, 34);       /* the door, with her green light under it */
    block(renderer, 0x191230, x - 8, y - 38, 16, 32);
    block(renderer, glow > 0.5f ? 0x6cc850 : 0x4c9a40, x - 8, y - 8, 16, 2);
    for (int row = 0; row < 18; row++) {                    /* the pediment */
        const int half = 2 + row * 2;
        fill_row(renderer, x - half - 1, y - 70 + row, 2 * half + 2, OUTLINE);
        fill_row(renderer, x - half, y - 70 + row, 2 * half, row < 3 ? 0xc8d4f0 : 0x505a84);
    }
    block(renderer, 0x8c98c0, x - 35, y - 54, 70, 3);
    block(renderer, OUTLINE, x - 1, y - 80, 3, 11);
    block(renderer, OUTLINE, x - 4, y - 77, 9, 3);
}

void draw_dead_tree(SDL_Renderer *renderer, int x, int y, int look)
{
    const ToonStance stance = { look % 2 != 0 ? -1 : 1, 1.0f, 1.0f, 0.0f };
    toon_begin(70, 56.0f, stance);
    toon_curve(P(0.0f, 0.0f), P(-6.0f, -30.0f), P(8.0f, -50.0f), P(0.0f, -78.0f), 7.0f, 2.6f, WOOD, TOON_ROUND, TOON_NEW);
    toon_curve(P(-1.0f, -38.0f), P(-14.0f, -52.0f), P(-28.0f, -52.0f), P(-36.0f, -68.0f), 3.4f, 0.6f, WOOD, TOON_ROUND, TOON_JOIN);
    toon_curve(P(-20.0f, -53.0f), P(-28.0f, -46.0f), P(-36.0f, -52.0f), P(-44.0f, -48.0f), 1.6f, 0.6f, WOOD, TOON_ROUND, TOON_JOIN);
    toon_curve(P(2.0f, -50.0f), P(16.0f, -58.0f), P(22.0f, -72.0f), P(40.0f, -76.0f), 3.0f, 0.6f, WOOD, TOON_ROUND, TOON_JOIN);
    toon_curve(P(18.0f, -66.0f), P(24.0f, -82.0f), P(16.0f, -90.0f), P(24.0f, -100.0f), 1.6f, 0.6f, WOOD, TOON_ROUND, TOON_JOIN);
    toon_curve(P(0.0f, -74.0f), P(-4.0f, -90.0f), P(-16.0f, -92.0f), P(-18.0f, -104.0f), 2.2f, 0.6f, WOOD, TOON_ROUND, TOON_JOIN);
    toon_curve(P(-4.0f, -2.0f), P(-10.0f, -4.0f), P(-14.0f, 0.0f), P(-20.0f, 0.0f), 3.0f, 0.8f, WOOD, TOON_ROUND, TOON_JOIN);       /* roots */
    toon_curve(P(4.0f, -2.0f), P(10.0f, -4.0f), P(12.0f, 0.0f), P(19.0f, 0.0f), 3.0f, 0.8f, WOOD, TOON_ROUND, TOON_JOIN);
    toon_ellipse(P(-1.0f, -30.0f), 2.4f, 4.0f, 0.1f, OUTLINE, TOON_FLAT, TOON_NEW);                                                  /* a hollow */
    toon_end(renderer, x, y, OUTLINE, 45);
}

void draw_railing(SDL_Renderer *renderer, int x, int y, int w)
{
    for (int at = 0; at < w; at += 7) {
        const int tall = 20 + (hash2(x + at, 3, 0x77u) % 3u == 0u ? -3 : 0);
        block(renderer, 0x14101e, x + at, y - tall, 2, tall);
        fill_row(renderer, x + at, y - tall, 1, 0x58628c);
        block(renderer, 0x14101e, x + at - 1, y - tall - 2, 4, 2);
        fill_row(renderer, x + at, y - tall - 4, 2, 0x58628c);
    }
    block(renderer, 0x14101e, x, y - 15, w, 2);
    block(renderer, 0x14101e, x, y - 5, w, 2);
}
