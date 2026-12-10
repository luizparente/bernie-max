#include "render/draw_map_balloon.h"

#include <math.h>

#include "render/menu_style.h"
#include "render/paint.h"

#define PERIOD   70.0f      /* seconds to drift from one side to the other (and a little beyond, so it enters and leaves unseen) */
#define RADIUS   10         /* the envelope, px */
#define OUTLINE  0x2a1420
#define STRIPE_A 0xd8342c
#define STRIPE_B 0xf6efe0
#define STRIPE_C 0x2f6fc0
#define BASKET   0x8a5a30

void draw_map_balloon(SDL_Renderer *renderer, int view_w, float time)
{
    const float u = fmodf(time / PERIOD, 1.0f);
    const int span = view_w + 4 * RADIUS;
    const int cx = (int)(u * (float)span) - 2 * RADIUS;
    const int cy = 40 + (int)lroundf(7.0f * sinf(time * 0.5f) + 3.0f * sinf(time * 1.3f));
    const float sway = 1.5f * sinf(time * 0.9f);

    /* A soft shadow of it on the clouds below, a dull dithered-looking ellipse. */
    menu_fill(renderer, cx - 7, cy + 40, 15, 2, 0x0a1830, 70);

    /* The envelope: rows of a rounded teardrop, each a run of three coloured stripes with a lit left edge. */
    for (int dy = -RADIUS; dy <= RADIUS + 4; dy++) {
        const float t = (float)dy / (float)RADIUS;
        const float w = t <= 0.4f ? sqrtf(1.0f - t * t) : 0.92f - (t - 0.4f) * 0.57f;     /* a round crown, tapering to the neck */
        const int half = (int)lroundf((float)RADIUS * w);
        menu_fill(renderer, cx - half - 1, cy + dy, 2 * half + 3, 1, OUTLINE, 255);
        for (int x = -half; x <= half; x++) {
            const int band = ((x + RADIUS + 3 * RADIUS) / 4) % 3;
            uint32_t rgb = band == 0 ? STRIPE_A : (band == 1 ? STRIPE_B : STRIPE_C);
            if (x < -half / 2) {
                rgb = rgb_mix(rgb, 0xffffff, 60);
            }
            menu_fill(renderer, cx + x, cy + dy, 1, 1, rgb, 255);
        }
    }
    menu_fill(renderer, cx - 3, cy - RADIUS, 6, 1, 0xffffff, 120);   /* a gleam on the crown */

    /* Ropes down to a basket that swings a little. */
    const int bx = cx + (int)lroundf(sway);
    const int by = cy + RADIUS + 9;
    menu_fill(renderer, cx - 3, cy + RADIUS + 3, 1, 6, OUTLINE, 255);
    menu_fill(renderer, cx + 3, cy + RADIUS + 3, 1, 6, OUTLINE, 255);
    menu_fill(renderer, bx - 4, by, 9, 6, OUTLINE, 255);
    menu_fill(renderer, bx - 3, by + 1, 7, 4, BASKET, 255);
    menu_fill(renderer, bx - 3, by + 1, 7, 1, 0xb98350, 255);

    /* The burner: a flame that flares every few seconds. */
    const float beat = fmodf(time, 3.4f);
    const int flame = beat < 0.5f ? 4 : 2;
    menu_fill(renderer, cx - 1, cy + RADIUS + 3 - flame / 2, 3, flame, 0xffb040, 230);
    menu_fill(renderer, cx, cy + RADIUS + 3 - flame / 2, 1, flame - 1, 0xfff0a0, 255);
}
