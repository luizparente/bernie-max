/*
 * draw_clock_hand.[ch] - See draw_clock_hand.h.
 */
#include "render/draw_clock_hand.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/clock_art.h"
#include "render/clock_paint.h"
#include "render/draw_util.h"
#include "render/shape_canvas.h"


void draw_clock_hand_at(SDL_Renderer *renderer, int cx, int cy, float length, float angle, bool hour)
{
    const float ux = sinf(angle);
    const float uy = -cosf(angle);
    const float half = length / 2.0f;
    shape_begin((int)half + 20);                                   /* the canvas sits on the middle of the blade */
    const float ax = -ux * half;
    const float ay = -uy * half;
    const float tx = ux * half;
    const float ty = uy * half;
    const float thick = hour ? 7.0f : 6.0f;
    clock_bar(ax, ay, tx - ux * 8.0f, ty - uy * 8.0f, thick, thick - 1.0f, METAL_BLUED, 4, 0);
    clock_bar(ax, ay, ax - ux * 12.0f, ay - uy * 12.0f, thick, 3.0f, METAL_BLUED, 4, 0);     /* the counterweight tail */
    clock_disc(ax - ux * 13.0f, ay - uy * 13.0f, 4.0f, METAL_BLUED, 4, 0);
    if (hour) {
        clock_disc(tx - ux * 14.0f - uy * 4.0f, ty - uy * 14.0f + ux * 4.0f, 5.2f, METAL_BLUED, 3, 0);
        clock_disc(tx - ux * 14.0f + uy * 4.0f, ty - uy * 14.0f - ux * 4.0f, 5.2f, METAL_BLUED, 3, 0);
        clock_disc(tx - ux * 13.0f, ty - uy * 13.0f, 2.4f, METAL_GOLD, 2, 1);
        clock_bar(tx - ux * 11.0f, ty - uy * 11.0f, tx, ty, 8.0f, 1.0f, METAL_BLUED, 3, 0);
    } else {
        clock_disc(tx - ux * 18.0f, ty - uy * 18.0f, 4.4f, METAL_BLUED, 3, 0);
        clock_disc(tx - ux * 18.0f, ty - uy * 18.0f, 1.8f, METAL_GOLD, 2, 1);
        clock_bar(tx - ux * 10.0f, ty - uy * 10.0f, tx, ty, 9.0f, 1.0f, METAL_BLUED, 3, 0);
    }
    for (float u = 6.0f; u < length - 24.0f; u += 1.0f) {          /* the gold line engraved down it */
        clock_dot(ax + ux * u, ay + uy * u, METAL_GOLD, TONE_LIT, 1, 0);
    }
    shape_end(renderer, cx + (int)lroundf(ux * half), cy + (int)lroundf(uy * half), CLOCK_INK, 0);
    shape_begin(12);
    clock_disc(0.0f, 0.0f, 8.0f, METAL_BRASS, 3, 0);
    clock_disc(0.0f, 0.0f, 4.5f, METAL_GOLD, 2, 1);
    clock_disc(0.0f, 0.0f, 1.8f, METAL_IRON, 1, 2);
    shape_end(renderer, cx, cy, CLOCK_INK, 0);
}

void draw_clock_hand(SDL_Renderer *renderer, const ClockMachine *hand, int origin_x)
{
    const bool hour = hand->dir != 0;
    draw_clock_hand_at(renderer, origin_x + to_pixel(hand->x), to_pixel(hand->y), hand->size, clock_hand_angle(hand), hour);
}
