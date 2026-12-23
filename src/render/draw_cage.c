/*
 * draw_cage.[ch] - See draw_cage.h.
 */
#include "render/draw_cage.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_toon.h"

#define OUTLINE 0x100c1a
#define RIM 90
#define RADIUS 60
#define RISE 42.0f

#define IRON 0x6a6e90
#define IRON_DEEP 0x3c3e5c
#define IRON_DARK 0x2a2a44
#define BRASS 0xc89838
#define GLOW 0x8cff5c

#define P(x, y) toon_pt((x), (y))

static const ToonStance k_plain = { 1, 1.0f, 1.0f, 0.0f };

/* A bar, bent outward by `bend` px at its middle. */
static void bar(float x, float top, float bottom, float bend, uint32_t colour)
{
    toon_curve(P(x, top), P(x + bend * 1.3f, top + (bottom - top) * 0.33f), P(x + bend * 1.3f, top + (bottom - top) * 0.66f), P(x, bottom), 1.0f, 1.0f, colour, TOON_ROUND, TOON_NEW);
}

void draw_cage_back(SDL_Renderer *renderer, int x, int y, float broken, int shake)
{
    toon_begin(RADIUS, RISE, k_plain);
    toon_ellipse(P(0.0f, -3.0f), 33.0f, 5.0f, 0.0f, IRON_DARK, TOON_ROUND, TOON_NEW);              /* the floor plate, seen from a little above */
    for (int i = -1; i <= 1; i++) {
        bar((float)i * 16.0f, -59.0f, -6.0f, broken * (float)i * 2.0f, IRON_DARK);
    }
    toon_end(renderer, x + shake, y, OUTLINE, 0);
}

void draw_cage_front(SDL_Renderer *renderer, int x, int y, float broken, float clock, int shake)
{
    toon_begin(RADIUS, RISE, k_plain);
    /* The front bars: the middle ones are the door, which swings away as it breaks. */
    static const float k_bar[6] = { -30.0f, -23.0f, -13.0f, 13.0f, 23.0f, 30.0f };
    for (int i = 0; i < 6; i++) {
        const bool door = i == 2 || i == 3;
        if (door && broken > 0.5f) {
            continue;
        }
        const float bend = broken > 0.0f && (i == 1 || i == 4) ? (i == 1 ? -7.0f : 7.0f) * broken : 0.0f;
        bar(k_bar[i], -59.0f, -2.0f, bend, IRON);
    }
    toon_curve(P(-32.0f, -2.0f), P(-11.0f, 3.0f), P(11.0f, 3.0f), P(32.0f, -2.0f), 2.6f, 2.6f, IRON_DEEP, TOON_ROUND, TOON_NEW);        /* the foot ring */
    toon_curve(P(-32.0f, -59.0f), P(-11.0f, -56.0f), P(11.0f, -56.0f), P(32.0f, -59.0f), 2.4f, 2.4f, IRON_DEEP, TOON_ROUND, TOON_NEW);    /* the top ring */
    for (int i = 0; i < 5; i++) {                                                       /* the ribs of the roof */
        const float at = -30.0f + 15.0f * (float)i;
        toon_curve(P(at, -59.0f), P(at * 0.9f, -67.0f), P(at * 0.35f, -71.0f), P(0.0f, -72.0f), 1.2f, 1.2f, IRON, TOON_ROUND, TOON_NEW);
    }
    toon_ball(P(0.0f, -73.0f), 3.2f, BRASS, TOON_NEW);
    toon_ball(P(0.0f, -78.0f), 2.0f, IRON, TOON_NEW);
    if (broken <= 0.5f) {
        /* Her padlock, breathing its green spell. */
        const float pulse = 0.5f + 0.5f * sinf(clock * 3.0f);
        toon_limb(P(-7.0f, -13.0f), P(7.0f, -13.0f), 1.4f, 1.4f, IRON_DEEP, TOON_ROUND, TOON_NEW);                       /* the hasp */
        toon_curve(P(-3.5f, -12.0f), P(-4.0f, -18.0f), P(4.0f, -18.0f), P(3.5f, -12.0f), 1.3f, 1.3f, BRASS, TOON_ROUND, TOON_NEW);
        toon_ellipse(P(0.0f, -9.0f), 6.0f, 5.0f, 0.0f, BRASS, TOON_ROUND, TOON_NEW);
        toon_ellipse(P(0.0f, -10.0f), 1.8f + 0.4f * pulse, 1.8f + 0.4f * pulse, 0.0f, GLOW, TOON_FLAT, TOON_NEW);
        toon_limb(P(0.0f, -9.0f), P(0.0f, -6.5f), 0.7f, 1.0f, GLOW, TOON_FLAT, TOON_JOIN);
        for (int i = 0; i < 5; i++) {
            const float a = clock * 1.6f + (float)i * 1.2566f;
            toon_dot(P(10.0f * cosf(a), -10.0f + 8.0f * sinf(a)), GLOW, TOON_NEW);
        }
    } else {
        /* The door thrown down on the floor. */
        for (int i = 0; i < 2; i++) {
            toon_limb(P(20.0f + (float)i * 8.0f, 2.0f), P(44.0f + (float)i * 6.0f, -6.0f + (float)i * 4.0f), 1.3f, 1.3f, IRON, TOON_ROUND, TOON_NEW);
        }
        toon_limb(P(24.0f, 3.0f), P(32.0f, 2.0f), 1.3f, 1.3f, IRON_DEEP, TOON_ROUND, TOON_NEW);
    }
    toon_end(renderer, x + shake, y, OUTLINE, RIM);
}
