/*
 * draw_clock_rack.[ch] - See draw_clock_rack.h.
 */
#include "render/draw_clock_rack.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/clock_art.h"
#include "render/clock_paint.h"
#include "render/draw_util.h"
#include "render/shape_canvas.h"

void draw_clock_rack(SDL_Renderer *renderer, const ClockMachine *rack, int origin_x)
{
    const float half = rack->size / 2.0f;
    const int cx = origin_x + to_pixel(clock_deck(rack).x + half);
    const int top = to_pixel(rack->y);
    shape_begin((int)half + 8);
    clock_box(-half, 0.0f, half, 6.0f, METAL_BRASS, 3, 0);                     /* the bar, its teal top the safe side */
    clock_box(-half, 0.0f, half, 2.0f, METAL_TEAL, 2, 0);
    for (float x = -half; x < half - 3.0f; x += 8.0f) {            /* square gear teeth cut underneath, dark iron tipped */
        clock_box(x + 1.0f, 6.0f, x + 6.0f, 10.0f, METAL_BRONZE, 3, 1);
        clock_box(x + 2.0f, 9.0f, x + 5.0f, 11.0f, METAL_IRON, 3, 1);
    }
    for (float x = -half + 4.0f; x < half - 2.0f; x += 8.0f) {     /* rivets along the bar */
        clock_dot(x, 3.0f, METAL_BRASS, TONE_GLINT, 1, 0);
        clock_dot(x - 1.0f, 4.0f, METAL_BRASS, TONE_DEEP, 1, 0);
    }
    shape_end(renderer, cx, top, CLOCK_INK, 0);
    shape_begin(12);                                               /* the guide it runs in, fixed to the wall */
    clock_box(-5.0f, -3.0f, 5.0f, 10.0f, METAL_BRASS, 1, 0);
    clock_box(-5.0f, 1.0f, 5.0f, 3.0f, METAL_BRONZE, 0, 0);
    shape_end(renderer, origin_x + to_pixel(rack->x + half), top, CLOCK_INK, 0);
}
