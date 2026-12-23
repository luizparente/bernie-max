/*
 * draw_ghost.[ch] - See draw_ghost.h.
 */
#include "render/draw_ghost.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_toon.h"

#define OUTLINE 0x2c3c70
#define RADIUS 34
#define PALE 0xe4f4ff
#define BEHIND 0xa4c4ec     /* the arm on the far side */
#define HOLLOW 0x141a3c
#define EYE 0xff3848
#define GLINT 0xffe0e4
#define FANG 0xffffff
#define TAIL_ALPHA 40       /* what is left of it at the tail's tip: it thins away into the night, smoothly (no checkerboard: the user, 2026-12-23) */

#define P(x, y) toon_pt((x), (y))

/* A mitten of a hand on the end of an arm, two fingers and a thumb spread to say boo. */
static void hand(ToonPt at, uint32_t colour, float lunge)
{
    toon_ball(at, 2.3f, colour, TOON_NEW);
    toon_limb(at, P(at.x + 3.0f + lunge, at.y - 2.2f - lunge), 1.3f, 0.8f, colour, TOON_ROUND, TOON_JOIN);
    toon_limb(at, P(at.x + 3.8f + lunge, at.y + 0.4f), 1.3f, 0.8f, colour, TOON_ROUND, TOON_JOIN);
    toon_limb(at, P(at.x + 0.4f, at.y - 3.4f), 1.2f, 0.7f, colour, TOON_ROUND, TOON_JOIN);
}

/* A hollow eye with a red light in it, under a brow that comes down toward the nose. */
static void eye(ToonPt at, float rx, float inward)
{
    toon_ellipse(at, rx, 2.9f, 0.3f * inward, HOLLOW, TOON_FLAT, TOON_NEW);
    toon_ellipse(P(at.x + 0.5f, at.y + 0.4f), 1.1f, 1.3f, 0.0f, EYE, TOON_FLAT, TOON_JOIN);
    toon_dot(P(at.x + 1.0f, at.y), GLINT, TOON_JOIN);
    toon_limb(P(at.x - 2.6f * inward, at.y - 5.6f), P(at.x + 1.8f * inward, at.y - 3.8f), 0.6f, 0.6f, OUTLINE, TOON_FLAT, TOON_JOIN);
}

void draw_ghost(SDL_Renderer *renderer, const GhostRig *ghost, int x, int y, int dir)
{
    const float c = ghost->clock, lunge = clampf(ghost->lunge, 0.0f, 1.0f);
    const float bob = 1.5f * sinf(c * 2.4f), wave = sinf(c * 6.0f), wave2 = sinf(c * 6.0f - 1.6f), wave3 = sinf(c * 6.0f - 3.2f);
    toon_begin(RADIUS, 0.0f, (ToonStance){ dir, 1.0f, 1.0f + 0.05f * sinf(c * 4.8f) - 0.08f * lunge, 0.22f * lunge });
    /* The far arm, behind everything, reaching out past the face. */
    toon_curve(P(6.0f, -1.0f + bob), P(10.0f, -1.0f + bob), P(13.0f + 2.0f * lunge, -1.0f - 3.0f * lunge + wave), P(14.5f + 3.0f * lunge, -4.0f - 3.0f * lunge + wave), 2.4f, 1.5f, BEHIND, TOON_ROUND, TOON_NEW);
    hand(P(15.0f + 3.0f * lunge, -4.5f - 3.0f * lunge + wave), BEHIND, lunge);
    /* The sheet: a domed head over a skirt that runs back into one long wavy tail, with two soft points hanging under it, all run into one. */
    toon_ellipse(P(3.0f, -8.0f + bob), 10.5f, 10.5f, 0.0f, PALE, TOON_ROUND, TOON_NEW);
    toon_curve(P(1.0f, -4.0f + bob), P(-3.0f, 6.0f + bob), P(-9.0f, -2.0f + wave2 * 2.0f), P(-15.0f, 4.0f + wave3 * 2.0f), 9.0f, 3.6f, PALE, TOON_ROUND, TOON_JOIN);
    toon_curve(P(-14.0f, 3.5f + wave3 * 2.0f), P(-18.0f, 7.0f + wave3 * 2.0f), P(-21.0f, 3.0f + wave * 2.0f), P(-24.0f, 1.0f + wave * 3.0f), 3.8f, 0.5f, PALE, TOON_ROUND, TOON_JOIN);
    toon_curve(P(3.0f, 0.0f + bob), P(4.0f, 7.0f + bob), P(2.0f, 10.0f + wave), P(-2.0f, 13.0f + wave2), 5.0f, 0.5f, PALE, TOON_ROUND, TOON_JOIN);
    toon_curve(P(-4.0f, 2.0f + bob), P(-4.0f, 7.0f + bob), P(-7.0f, 10.0f + wave2), P(-11.0f, 11.0f + wave3 * 1.5f), 4.2f, 0.5f, PALE, TOON_ROUND, TOON_JOIN);
    /* The face. */
    eye(P(2.4f, -10.0f + bob), 2.3f, 1.0f);
    eye(P(9.6f, -10.0f + bob), 1.9f, -1.0f);
    if (lunge < 0.5f) {                                 /* drifting: a wicked little grin with two fangs */
        const ToonPt grin[6] = { P(1.4f, -4.6f + bob), P(5.6f, -3.6f + bob), P(11.4f, -5.0f + bob), P(10.0f, -1.6f + bob), P(6.6f, -0.2f + bob), P(3.4f, -1.4f + bob) };
        toon_poly(grin, 6, HOLLOW, TOON_FLAT, TOON_NEW);
    } else {                                            /* at him: a great howl */
        toon_ellipse(P(6.6f, -1.8f + bob), 3.4f, 3.6f + 0.6f * wave, 0.0f, HOLLOW, TOON_FLAT, TOON_NEW);
        toon_ellipse(P(6.8f, 0.4f + bob), 2.0f, 1.2f, 0.0f, 0x7a2848, TOON_FLAT, TOON_JOIN);
    }
    const float teeth = lunge < 0.5f ? -3.6f : -4.6f;
    toon_limb(P(4.4f, teeth + bob), P(4.6f, teeth + 2.0f + bob), 0.9f, 0.3f, FANG, TOON_FLAT, TOON_JOIN);
    toon_limb(P(8.8f, teeth - 0.2f + bob), P(8.6f, teeth + 1.8f + bob), 0.9f, 0.3f, FANG, TOON_FLAT, TOON_JOIN);
    /* The near arm, low in front, clear of the mouth. */
    toon_curve(P(3.0f, 2.0f + bob), P(7.0f, 6.0f + bob), P(11.0f + 3.0f * lunge, 6.0f - 5.0f * lunge - wave), P(13.0f + 4.0f * lunge, 3.0f - 4.0f * lunge - wave), 2.8f, 1.7f, PALE, TOON_ROUND, TOON_NEW);
    toon_gap_tip(P(3.0f, 2.0f + bob), P(7.0f, 6.0f + bob), 2.8f);
    hand(P(13.5f + 4.0f * lunge, 2.5f - 4.0f * lunge - wave), PALE, lunge);
    toon_fade(P(-2.0f, 0.0f), P(-23.0f, 5.0f), TAIL_ALPHA);
    toon_end(renderer, x, y, OUTLINE, 80);
}
