/*
 * draw_clock_weight.[ch] - See draw_clock_weight.h.
 */
#include "render/draw_clock_weight.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/clock_art.h"
#include "render/clock_paint.h"
#include "render/draw_util.h"
#include "render/shape_canvas.h"

void draw_clock_weight(SDL_Renderer *renderer, const ClockMachine *weight, int origin_x)
{
    const int cx = origin_x + to_pixel(weight->x);
    const int top = to_pixel(weight->y);
    const int y = top + (int)CLOCK_WEIGHT_HANG + (int)lroundf(clock_weight_drop(weight) * weight->size);
    for (int link = top; link < y - 10; link++) {
        const int k = (link - top) % 5;
        fill_square(renderer, CLOCK_INK, cx - (k < 3 ? 2 : 1), link, k < 3 ? 1 : 1);
        fill_square(renderer, clock_tone(METAL_STEEL, k < 3 ? TONE_LIT : TONE_SHADE), cx - (k < 3 ? 1 : 0), link, 1);
        fill_square(renderer, clock_tone(METAL_STEEL, TONE_MID), cx + (k < 3 ? 1 : 0), link, 1);
        fill_square(renderer, CLOCK_INK, cx + (k < 3 ? 2 : 1), link, 1);
    }
    shape_begin(10);
    clock_disc(0.0f, 0.0f, 6.0f, METAL_BRONZE, 2, 0);
    clock_disc(0.0f, 0.0f, 2.2f, METAL_GOLD, 1, 1);
    shape_end(renderer, cx, top, CLOCK_INK, 0);
    shape_begin(18);
    clock_disc(0.0f, -11.0f, 3.0f, METAL_STEEL, 4, 0);
    clock_box(-8.0f, -9.0f, 8.0f, 12.0f, METAL_IRON, 3, 1);
    clock_box(-9.0f, -8.0f, 9.0f, -4.0f, METAL_BRASS, 2, 2);
    clock_box(-9.0f, 7.0f, 9.0f, 11.0f, METAL_BRASS, 2, 2);
    clock_bar(-2.0f, -1.0f, 2.0f, 4.0f, 1.4f, 1.4f, METAL_GOLD, 1, 1);        /* an engraved X */
    clock_bar(2.0f, -1.0f, -2.0f, 4.0f, 1.4f, 1.4f, METAL_GOLD, 1, 1);
    shape_end(renderer, cx, y, CLOCK_INK, 0);
}
