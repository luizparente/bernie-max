/*
 * draw_clock_lift.[ch] - See draw_clock_lift.h.
 */
#include "render/draw_clock_lift.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/clock_art.h"
#include "render/clock_paint.h"
#include "render/draw_util.h"
#include "render/shape_canvas.h"

#define CHAIN_PX   96

static void chain(SDL_Renderer *renderer, int x, int from, int to)
{
    for (int y = from; y < to; y++) {                              /* links seen face on and edge on, turn about */
        const int k = ((y - from) % 6 + 6) % 6;
        if (k < 4) {
            const int wide = k == 0 || k == 3 ? 0 : 1;
            fill_square(renderer, CLOCK_INK, x - wide - 1, y, 1);
            fill_square(renderer, clock_tone(METAL_STEEL, TONE_SHADE), x - wide, y, 1);
            fill_square(renderer, clock_tone(METAL_STEEL, TONE_LIT), x + wide, y, 1);
            fill_square(renderer, CLOCK_INK, x + wide + 1, y, 1);
        } else {
            fill_square(renderer, CLOCK_INK, x - 1, y, 1);
            fill_square(renderer, clock_tone(METAL_STEEL, TONE_MID), x, y, 1);
            fill_square(renderer, CLOCK_INK, x + 1, y, 1);
        }
    }
}

void draw_clock_lift(SDL_Renderer *renderer, const ClockMachine *lift, int origin_x)
{
    const int cx = origin_x + to_pixel(lift->x);
    const float half = lift->size / 2.0f;
    const int top = to_pixel(clock_deck(lift).y);
    const int pulley = to_pixel(lift->y) - CHAIN_PX;
    chain(renderer, cx - (int)half + 4, pulley, top);
    chain(renderer, cx + (int)half - 5, pulley, top);
    shape_begin((int)half + 6);                                    /* the head beam and its two pulleys */
    clock_box(-half - 2.0f, -3.0f, half + 2.0f, 2.0f, METAL_IRON, 3, 0);
    for (int end = -1; end <= 1; end += 2) {
        clock_disc((float)end * (half - 4.0f), 1.0f, 4.5f, METAL_BRONZE, 2, 1);
        clock_disc((float)end * (half - 4.0f), 1.0f, 1.6f, METAL_GOLD, 1, 2);
    }
    shape_end(renderer, cx, pulley, CLOCK_INK, 0);
    shape_begin((int)half + 6);                                    /* the deck */
    clock_box(-half, 0.0f, half, 5.0f, METAL_BRASS, 3, 0);
    clock_box(-half, 0.0f, half, 2.0f, METAL_TEAL, 2, 0);
    for (float x = -half + 3.0f; x < half - 1.0f; x += 6.0f) {
        clock_dot(x, 3.0f, METAL_BRASS, TONE_GLINT, 1, 0);
    }
    for (int end = -1; end <= 1; end += 2) {
        clock_box((float)end * (half - 4.0f) - 2.0f, -2.0f, (float)end * (half - 4.0f) + 2.0f, 1.0f, METAL_IRON, 1, 1);
    }
    shape_end(renderer, cx, top, CLOCK_INK, 0);
}
