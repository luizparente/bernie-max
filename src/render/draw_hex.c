/*
 * draw_hex.[ch] - See draw_hex.h.
 */
#include "render/draw_hex.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/draw_toon.h"
#include "render/draw_util.h"

#define OUTLINE 0x0c2c14
#define P(x, y) toon_pt((x), (y))

void draw_hex(SDL_Renderer *renderer, int x, int y, float heading, float time)
{
    const float c = cosf(heading), s = sinf(heading), flick = sinf(time * 23.0f);
    for (int i = 0; i < 10; i++) {                           /* sparks left behind */
        const float u = fmodf(time * 2.6f + (float)i * 0.1f, 1.0f), side = sinf((float)i * 2.7f + u * 6.0f) * 6.0f * u;
        fill_square(renderer, u < 0.4f ? 0xe8ffd0 : u < 0.7f ? 0x8cff5c : 0x7b34b4, x - (int)lroundf(c * (8.0f + u * 24.0f) - s * side), y - (int)lroundf(s * (8.0f + u * 24.0f) + c * side),
                    u < 0.45f ? 2 : 1);
    }
    toon_begin(30, 0.0f, (ToonStance){ 1, 1.0f, 1.0f, 0.0f });
    /* Tongues of flame streaming back the way it came; the face stays upright, whichever way it flies. */
    for (int i = -1; i <= 1; i++) {
        const float spread = (float)i * 5.0f, lick = (i == 0 ? flick : -flick) * 2.5f;
        const float long_ = i == 0 ? 21.0f : 15.0f;
        const ToonPt root = P(-s * spread * 0.6f, c * spread * 0.6f);
        const ToonPt tip = P(-c * long_ - s * (spread + lick), -s * long_ + c * (spread + lick));
        toon_curve(root, toon_mix(root, tip, 0.35f), P(tip.x + c * 6.0f - s * lick, tip.y + s * 6.0f + c * lick), tip, 3.0f, 0.5f, 0x48b840, TOON_FLAT, i == -1 ? TOON_NEW : TOON_JOIN);
    }
    toon_ball(P(0.0f, 0.0f), 6.6f + 0.5f * flick, 0x78e850, TOON_JOIN);
    toon_ellipse(P(0.0f, 0.0f), 4.6f, 4.4f, 0.0f, 0xd8ffb0, TOON_FLAT, TOON_JOIN);
    toon_limb(P(-3.0f, -2.8f), P(-1.0f, -1.2f), 0.8f, 0.8f, OUTLINE, TOON_FLAT, TOON_JOIN);      /* its scowl and grin */
    toon_limb(P(3.0f, -2.8f), P(1.0f, -1.2f), 0.8f, 0.8f, OUTLINE, TOON_FLAT, TOON_JOIN);
    toon_curve(P(-3.4f, 1.0f), P(-2.0f, 4.0f), P(2.0f, 4.0f), P(3.4f, 1.0f), 0.8f, 0.8f, OUTLINE, TOON_FLAT, TOON_JOIN);
    toon_end(renderer, x, y, OUTLINE, 0);
}
