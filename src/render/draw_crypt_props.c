/*
 * draw_crypt_props.[ch] - See draw_crypt_props.h.
 */
#include "render/draw_crypt_props.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_toon.h"
#include "render/draw_util.h"
#include "render/paint.h"
#include "render/soft_glow.h"

#define OUTLINE 0x140c1c
#define P(x, y) toon_pt((x), (y))

static const ToonStance k_plain = { 1, 1.0f, 1.0f, 0.0f };

#define WOOD 0x8c5a34
#define WOOD_DEEP 0x5a361e
#define IRON 0x6e6888
#define IRON_LIT 0xb4aecc
#define PITCH 0x4a3240

void draw_pole_torch_glow(SDL_Renderer *renderer, int x, int floor_y, float time, int seed)
{
    const float a = time * 11.0f + (float)seed * 2.1f;
    soft_glow_draw(renderer, (SDL_Rect){ x - 4, floor_y - 49, 9, 11 }, 20, 0xff8a28u, SOFT_GLOW_PEAK + 8.0f * sinf(a * 0.6f));
}

void draw_pole_torch(SDL_Renderer *renderer, int x, int floor_y, float time, int seed)
{
    toon_begin(32, 28.0f, k_plain);
    /* Two braces and a stone at the foot, so that it stands. */
    toon_limb(P(-1.0f, -11.0f), P(-7.0f, -2.0f), 1.7f, 1.9f, WOOD_DEEP, TOON_ROUND, TOON_NEW);
    toon_limb(P(1.0f, -11.0f), P(7.0f, -2.0f), 1.7f, 1.9f, WOOD_DEEP, TOON_ROUND, TOON_NEW);
    toon_limb(P(0.0f, -2.0f), P(0.0f, -34.0f), 2.6f, 2.2f, WOOD, TOON_ROUND, TOON_NEW);                    /* the post, its grain and a knot */
    toon_limb(P(-0.8f, -5.0f), P(-0.8f, -17.0f), 0.5f, 0.5f, WOOD_DEEP, TOON_FLAT, TOON_JOIN);
    toon_limb(P(0.8f, -16.0f), P(0.8f, -28.0f), 0.5f, 0.5f, WOOD_DEEP, TOON_FLAT, TOON_JOIN);
    toon_ellipse(P(0.0f, -22.0f), 1.0f, 1.6f, 0.0f, WOOD_DEEP, TOON_FLAT, TOON_JOIN);
    toon_ellipse(P(-4.5f, -2.0f), 3.6f, 2.4f, 0.0f, 0x5c566e, TOON_ROUND, TOON_NEW);
    toon_ellipse(P(3.5f, -1.6f), 2.6f, 1.8f, 0.0f, 0x4c4860, TOON_ROUND, TOON_NEW);
    for (int i = 0; i < 2; i++) {                                                                           /* two iron bands, a rivet in each */
        const float at = i == 0 ? -12.0f : -30.0f;
        toon_limb(P(-2.6f, at), P(2.6f, at), 1.4f, 1.4f, IRON, TOON_ROUND, TOON_NEW);
        toon_dot(P(-0.5f, at - 0.5f), IRON_LIT, TOON_JOIN);
    }
    /* The head: a wrap of pitch cloth in an iron basket. */
    toon_limb(P(0.0f, -36.0f), P(0.0f, -40.0f), 2.8f, 3.4f, PITCH, TOON_ROUND, TOON_NEW);
    toon_limb(P(-4.5f, -36.0f), P(4.5f, -36.0f), 1.7f, 1.7f, IRON, TOON_ROUND, TOON_NEW);
    toon_limb(P(-4.5f, -36.0f), P(-5.6f, -41.0f), 0.9f, 0.7f, IRON, TOON_ROUND, TOON_JOIN);
    toon_limb(P(4.5f, -36.0f), P(5.6f, -41.0f), 0.9f, 0.7f, IRON, TOON_ROUND, TOON_JOIN);
    const float a = time * 11.0f + (float)seed * 2.1f;
    const float sway = sinf(a) * 1.4f + sinf(a * 2.3f) * 0.7f, tall = 9.0f + 1.5f * sinf(a * 1.7f);
    toon_curve(P(0.0f, -41.0f), P(-5.0f, -44.0f), P(2.0f + sway, -41.0f - tall * 0.6f), P(sway * 1.6f, -41.0f - tall), 4.6f, 0.6f, 0xf2601c, TOON_FLAT, TOON_NEW);
    toon_curve(P(0.0f, -40.0f), P(3.0f, -43.0f), P(-2.0f + sway * 0.5f, -44.0f), P(sway * 0.6f, -40.0f - tall * 0.7f), 3.2f, 0.5f, 0xffa828, TOON_FLAT, TOON_JOIN);
    toon_ellipse(P(sway * 0.2f, -40.0f), 2.0f, 3.0f, 0.0f, 0xfff0a0, TOON_FLAT, TOON_JOIN);
    /* It stands on the floor with no line of ink under it. */
    const SDL_Rect above = { x - 34, floor_y - 80, 69, 80 };
    SDL_RenderSetClipRect(renderer, &above);
    toon_end(renderer, x, floor_y, OUTLINE, 0);
    SDL_RenderSetClipRect(renderer, NULL);
    for (int i = 0; i < 3; i++) {                       /* sparks going up */
        const float u = fmodf(time * 0.8f + (float)(i * 37 + seed * 13 % 29) / 100.0f * 3.0f, 1.0f);
        fill_square(renderer, i == 0 ? 0xfff0a0 : 0xffa828, x + (int)lroundf(sinf(u * 9.0f + (float)i * 2.0f) * 3.0f), floor_y - 48 - (int)(u * 20.0f), 1);
    }
}

void draw_floor_skull(SDL_Renderer *renderer, int x, int y, int look)
{
    const ToonStance stance = { 1, 1.0f, 1.0f, look == 1 ? 0.5f : 0.0f };
    toon_begin(20, 6.0f, stance);
    if (look == 2) {
        toon_limb(P(4.0f, -1.5f), P(14.0f, -2.5f), 1.1f, 1.1f, 0xcabcb4, TOON_ROUND, TOON_NEW);
        toon_ball(P(14.0f, -1.5f), 1.7f, 0xcabcb4, TOON_JOIN);
        toon_ball(P(14.5f, -4.0f), 1.5f, 0xcabcb4, TOON_JOIN);
    }
    toon_ellipse(P(0.0f, -6.5f), 5.6f, 5.0f, 0.0f, 0xd8ccc0, TOON_ROUND, TOON_NEW);
    toon_ellipse(P(1.5f, -2.5f), 3.6f, 2.4f, 0.0f, 0xcabcb4, TOON_ROUND, TOON_JOIN);
    toon_ellipse(P(-0.8f, -5.8f), 1.7f, 1.9f, 0.0f, 0x241830, TOON_FLAT, TOON_JOIN);
    toon_ellipse(P(3.4f, -5.8f), 1.3f, 1.8f, 0.0f, 0x241830, TOON_FLAT, TOON_JOIN);
    toon_dot(P(1.6f, -3.4f), 0x241830, TOON_JOIN);
    toon_dot(P(0.2f, -1.4f), 0x241830, TOON_JOIN);
    toon_dot(P(2.6f, -1.4f), 0x241830, TOON_JOIN);
    toon_end(renderer, x, y, OUTLINE, 50);
}

void draw_secret_passage(SDL_Renderer *renderer, int x, int y, float open, float time)
{
    const float o = clampf(open, 0.0f, 1.0f);
    const int sunk = (int)lroundf(o * (float)(PASSAGE_H - 4));
    for (int dy = 0; dy < PASSAGE_H; dy++) {
        const int from_top = dy;
        const float u = from_top < 16 ? 1.0f - (float)from_top / 16.0f : 0.0f;
        const int half = (int)lroundf((float)(PASSAGE_W / 2) * sqrtf(maxf(1.0f - u * u, 0.0f)));
        const int row = y - PASSAGE_H + dy;
        fill_row(renderer, x - half - 2, row, 2 * half + 4, 0x6a5874);              /* the carved frame */
        if (dy < 2) {
            continue;
        }
        const int in = half - 1;
        if (dy < sunk + 2) {                                        /* the way out: cold moonlight, brighter at the top */
            const uint32_t sky = dy < 16 ? 0x3c5c9c : dy < 32 ? 0x2c4478 : 0x1c2c54;
            fill_row(renderer, x - in, row, 2 * in, sky);
        } else {
            fill_row(renderer, x - in, row, 2 * in, 0x2e243c);                      /* the slab, sinking */
            if ((dy - sunk) % 11 == 0) {
                fill_row(renderer, x - in, row, 2 * in, 0x17101f);
            }
        }
    }
    if (sunk > 2 && sunk < PASSAGE_H - 6) {
        fill_row(renderer, x - PASSAGE_W / 2 + 1, y - PASSAGE_H + sunk + 2, PASSAGE_W - 2, 0xb8d8ff);      /* the slab's lit edge */
    }
    for (int i = 0; i < 8; i++) {                                   /* motes drifting in */
        const float u = fmodf(time * 0.25f + (float)i * 0.131f, 1.0f);
        if (o > 0.2f) {
            fill_square(renderer, 0xd8ecff, x - 16 + (i * 13) % 32 + (int)lroundf(sinf(u * 8.0f + (float)i) * 3.0f), y - 4 - (int)(u * (float)(PASSAGE_H - 14) * o), 1);
        }
    }
}
