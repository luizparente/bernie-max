/*
 * draw_sleigh.[ch] - See draw_sleigh.h.
 */
#include "render/draw_sleigh.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_toon.h"

#define OUTLINE 0x200c14
#define RIM 100
#define RED 0xc8242e
#define RED_DEEP 0x8a1428
#define GOLD 0xf2c442
#define GOLD_DEEP 0xb0801c
#define SACK 0xa8763c
#define SACK_DEEP 0x7a5030
#define GREEN 0x2f8a4a

#define P(x, y) toon_pt((x), (y))

static const ToonStance k_plain = { 1, 1.0f, 1.0f, 0.0f };
static const ToonStance k_sleigh = { 1, SLEIGH_SIZE, 1.0f, 0.0f };

static void gift_box(float x, float y, float half, int look, float spin)
{
    static const uint32_t k_paper[5] = { 0x3c7cd8, 0x34a05a, 0xd83c50, 0x9050c8, 0xf0902c };
    static const uint32_t k_ribbon[5] = { 0xffd34a, 0xffffff, 0xffd34a, 0x80e8ff, 0xffffff };
    const float c = cosf(spin) * half, s = sinf(spin) * half;
    const ToonPt box[] = { P(x - c + s, y - s - c), P(x + c + s, y + s - c), P(x + c - s, y + s + c), P(x - c - s, y - s + c) };
    toon_poly(box, 4, k_paper[((look % 5) + 5) % 5], TOON_ROUND, TOON_NEW);
    const uint32_t ribbon = k_ribbon[((look % 5) + 5) % 5];
    toon_limb(P(x + s, y - c), P(x - s, y + c), 0.9f, 0.9f, ribbon, TOON_FLAT, TOON_JOIN);
    toon_limb(P(x - c, y - s), P(x + c, y + s), 0.9f, 0.9f, ribbon, TOON_FLAT, TOON_JOIN);
    toon_ball(P(x + s * 1.35f - c * 0.3f, y - c * 1.35f - s * 0.3f), half * 0.32f, ribbon, TOON_NEW);        /* the bow */
    toon_ball(P(x + s * 1.35f + c * 0.3f, y - c * 1.35f + s * 0.3f), half * 0.32f, ribbon, TOON_JOIN);
}

void draw_gift(SDL_Renderer *renderer, int x, int y, int look, float spin)
{
    toon_begin(14, 0.0f, k_plain);
    gift_box(0.0f, 0.0f, 5.0f, look, spin);
    toon_end(renderer, x, y, OUTLINE, RIM);
}

void draw_sleigh_back(SDL_Renderer *renderer, int x, int y, float time)
{
    /* The sack of presents, heaped at the back. */
    toon_begin(44, 34.0f, k_sleigh);
    const float jig = sinf(time * 5.0f) * 0.6f;
    gift_box(-9.0f, -52.0f + jig, 6.0f, 1, -0.3f);
    gift_box(4.0f, -54.0f - jig, 5.0f, 2, 0.4f);
    gift_box(-1.0f, -48.0f + jig, 6.0f, 0, 0.1f);
    toon_ellipse(P(-3.0f, -28.0f), 19.0f, 18.0f, 0.0f, SACK, TOON_ROUND, TOON_NEW);
    toon_ellipse(P(-8.0f, -22.0f), 16.0f, 14.0f, 0.0f, SACK, TOON_ROUND, TOON_JOIN);
    toon_curve(P(-17.0f, -42.0f), P(-7.0f, -47.0f), P(4.0f, -47.0f), P(13.0f, -41.0f), 3.6f, 3.6f, SACK_DEEP, TOON_ROUND, TOON_NEW);        /* its rolled mouth */
    toon_curve(P(-8.0f, -36.0f), P(-12.0f, -28.0f), P(-6.0f, -22.0f), P(-10.0f, -14.0f), 0.7f, 0.7f, SACK_DEEP, TOON_FLAT, TOON_JOIN);
    toon_end(renderer, x - (int)lroundf(30.0f * SLEIGH_SIZE), y, OUTLINE, RIM);
    /* The far side of the sleigh. */
    toon_begin(70, 20.0f, k_sleigh);
    toon_curve(P(-48.0f, -34.0f), P(-20.0f, -26.0f), P(20.0f, -26.0f), P(46.0f, -38.0f), 3.0f, 3.0f, RED_DEEP, TOON_ROUND, TOON_NEW);
    toon_end(renderer, x, y, OUTLINE, 0);
}

void draw_sleigh_front(SDL_Renderer *renderer, int x, int y, float time)
{
    toon_begin(76, 24.0f, k_sleigh);
    /* The runner: one long golden curl. */
    toon_curve(P(-54.0f, -2.0f), P(-20.0f, 1.0f), P(30.0f, 2.0f), P(52.0f, -4.0f), 2.2f, 2.2f, GOLD, TOON_ROUND, TOON_NEW);
    toon_curve(P(52.0f, -4.0f), P(72.0f, -14.0f), P(66.0f, -34.0f), P(56.0f, -26.0f), 2.2f, 1.0f, GOLD, TOON_ROUND, TOON_JOIN);
    toon_curve(P(-54.0f, -2.0f), P(-64.0f, -4.0f), P(-66.0f, -12.0f), P(-58.0f, -12.0f), 2.0f, 1.0f, GOLD, TOON_ROUND, TOON_JOIN);
    for (int i = -1; i <= 1; i++) {                                                 /* the struts */
        toon_limb(P((float)i * 28.0f, -1.0f), P((float)i * 26.0f, -12.0f), 1.8f, 1.8f, GOLD_DEEP, TOON_ROUND, TOON_NEW);
    }
    /* The body: swelling at the back into a high curled seat-back, sweeping up to the dash in front. */
    const ToonPt body[] = { P(-46.0f, -9.0f), P(-54.0f, -20.0f), P(-56.0f, -40.0f), P(-50.0f, -46.0f), P(-44.0f, -38.0f), P(-34.0f, -24.0f), P(-10.0f, -19.0f), P(18.0f, -21.0f),
                            P(36.0f, -33.0f), P(46.0f, -44.0f), P(54.0f, -40.0f), P(52.0f, -22.0f), P(42.0f, -10.0f), P(20.0f, -7.0f), P(-20.0f, -7.0f) };
    toon_poly(body, 15, RED, TOON_ROUND, TOON_NEW);
    toon_curve(P(-50.0f, -46.0f), P(-44.0f, -20.0f), P(-20.0f, -18.0f), P(0.0f, -19.0f), 2.0f, 2.0f, GOLD, TOON_ROUND, TOON_NEW);       /* the gold rail */
    toon_curve(P(0.0f, -19.0f), P(24.0f, -20.0f), P(38.0f, -32.0f), P(46.0f, -44.0f), 2.0f, 2.0f, GOLD, TOON_ROUND, TOON_JOIN);
    toon_curve(P(46.0f, -44.0f), P(56.0f, -50.0f), P(60.0f, -40.0f), P(52.0f, -39.0f), 2.0f, 0.8f, GOLD, TOON_ROUND, TOON_JOIN);
    toon_curve(P(-40.0f, -13.0f), P(-20.0f, -10.0f), P(10.0f, -10.0f), P(36.0f, -15.0f), 1.0f, 1.0f, GOLD_DEEP, TOON_FLAT, TOON_NEW);
    /* A holly sprig on its side. */
    for (int i = -1; i <= 1; i += 2) {
        toon_ellipse(P(5.0f * (float)i, -16.0f), 5.0f, 2.6f, 0.5f * (float)i, GREEN, TOON_ROUND, TOON_NEW);
    }
    toon_ball(P(0.0f, -17.5f), 2.0f, 0xff4050, TOON_NEW);
    toon_ball(P(2.2f, -14.5f), 1.8f, 0xff4050, TOON_NEW);
    toon_ball(P(-2.2f, -14.8f), 1.8f, 0xff4050, TOON_NEW);
    toon_ball(P(56.0f, -29.0f + 0.8f * sinf(time * 9.0f)), 3.0f, GOLD, TOON_NEW);                                               /* a swinging bell */
    toon_end(renderer, x, y, OUTLINE, RIM);
}
