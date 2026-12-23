/*
 * draw_clock_spikes.[ch] - See draw_clock_spikes.h.
 */
#include "render/draw_clock_spikes.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/clock_art.h"
#include "render/clock_paint.h"
#include "render/draw_util.h"
#include "render/shape_canvas.h"

#define ROLL   2.4f            /* rows a second */

void draw_clock_spikes(SDL_Renderer *renderer, const ClockMachine *drum, int origin_x)
{
    const int cx = origin_x + to_pixel(drum->x);
    const int floor_y = to_pixel(drum->y);
    const float half = drum->size / 2.0f;
    shape_begin((int)half + 14);                                   /* the floor is 12 px under the canvas's middle */
    for (int end = -1; end <= 1; end += 2) {
        clock_bar((float)end * (half + 4.0f), 10.0f, (float)end * (half + 4.0f), 2.0f, 5.0f, 4.0f, METAL_BRONZE, 5, 0);
        clock_box((float)end * (half + 4.0f) - 4.0f, 9.0f, (float)end * (half + 4.0f) + 4.0f, 12.0f, METAL_IRON, 4, 0);
    }
    clock_box(-half, -2.0f, half, 8.0f, METAL_BRONZE, 3, 1);
    const float roll = drum->clock * ROLL + drum->phase;
    for (int row = 0; row < 3; row++) {
        float u = ((float)row + roll) / 3.0f;
        u -= floorf(u);
        const float y = -2.0f + 10.0f * (1.0f - cosf(u * 3.14159f)) / 2.0f;
        const float len = 7.0f * sinf(u * 3.14159f);
        for (float x = -half + 3.0f + (float)(row % 2) * 3.0f; x < half - 2.0f; x += 7.0f) {
            clock_bar(x, y, x + 1.0f, y - 2.0f - len * 0.6f, 3.4f, 0.8f, METAL_STEEL, 1, 2);
        }
    }
    clock_box(-half - 2.0f, -2.0f, -half + 1.0f, 8.0f, METAL_BRASS, 0, 3);
    clock_box(half - 1.0f, -2.0f, half + 2.0f, 8.0f, METAL_BRASS, 0, 3);
    shape_end(renderer, cx, floor_y - 12, CLOCK_INK, 0);
}
