/*
 * draw_clock_rail.[ch] - See draw_clock_rail.h.
 */
#include "render/draw_clock_rail.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/clock_art.h"
#include "render/clock_paint.h"
#include "render/draw_util.h"
#include "render/shape_canvas.h"

void draw_clock_rail(SDL_Renderer *renderer, const ClockMachine *rail, int origin_x)
{
    const int cx = origin_x + to_pixel(rail->x);
    const int top = to_pixel(rail->y);
    const float half = rail->size / 2.0f;
    const int reach = (int)(half + CLOCK_RAIL_RUN);
    for (int x = -reach; x <= reach; x++) {                        /* the rail */
        fill_square(renderer, CLOCK_INK, cx + x, top + 10, 1);
        fill_square(renderer, clock_tone(METAL_BRASS, TONE_LIT), cx + x, top + 11, 1);
        fill_square(renderer, clock_tone(METAL_BRASS, TONE_SHADE), cx + x, top + 12, 1);
        fill_square(renderer, CLOCK_INK, cx + x, top + 13, 1);
    }
    for (int end = -1; end <= 1; end += 2) {                       /* its stops and brackets */
        shape_begin(8);
        clock_box(-3.0f, -5.0f, 3.0f, 6.0f, METAL_IRON, 1, 0);
        clock_dot(1.0f, -3.0f, METAL_STEEL, TONE_GLINT, 0, 0);
        shape_end(renderer, cx + end * reach, top + 10, CLOCK_INK, 0);
    }
    const int x = origin_x + to_pixel(clock_deck(rail).x + half);
    shape_begin((int)half + 6);
    clock_box(-half, -6.0f, half, -2.0f, METAL_WALNUT, 2, 0);
    clock_box(-half, -6.0f, half, -4.0f, METAL_TEAL, 1, 0);
    clock_box(-half, -2.0f, half, 1.0f, METAL_BRASS, 1, 1);
    for (int end = -1; end <= 1; end += 2) {
        clock_disc((float)end * (half - 6.0f), 2.5f, 3.6f, METAL_BRONZE, 0, 2);
        clock_dot((float)end * (half - 6.0f), 2.0f, METAL_STEEL, TONE_GLINT, 0, 2);
    }
    shape_end(renderer, x, top + 6, CLOCK_INK, 0);
}
