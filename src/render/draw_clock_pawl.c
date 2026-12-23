/*
 * draw_clock_pawl.[ch] - See draw_clock_pawl.h.
 */
#include "render/draw_clock_pawl.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/clock_art.h"
#include "render/clock_paint.h"
#include "render/draw_util.h"
#include "render/shape_canvas.h"

void draw_clock_pawl_at(SDL_Renderer *renderer, int cx, int floor_y, int state)
{
    shape_begin(24);                                               /* the block's foot is 12 px under the canvas's middle */
    clock_box(-11.0f, 6.0f, 11.0f, 12.0f, METAL_BRONZE, 4, 0);
    clock_dot(-8.0f, 8.0f, METAL_BRASS, TONE_GLINT, 3, 0);
    clock_dot(7.0f, 8.0f, METAL_BRASS, TONE_GLINT, 3, 0);
    const bool snapped = state == 2;
    const int coils = 3;
    const float gap = snapped ? 1.6f : 3.0f;
    for (int i = 0; i < coils; i++) {
        const float y = 5.0f - (float)i * gap;
        clock_bar(1.0f, y, 8.0f, y - 1.0f, 1.8f, 1.8f, METAL_STEEL, 3, 1);
    }
    clock_disc(-7.0f, 2.0f, 3.6f, METAL_IRON, 2, 2);                /* the arbor */
    const ClockMetal jaw = state == 1 ? METAL_GOLD : METAL_BRASS;
    const float tip_x = 9.0f;
    const float tip_y = snapped ? 0.0f : -11.0f;
    clock_bar(-7.0f, 2.0f, tip_x, tip_y, 5.0f, 4.0f, jaw, 1, 3);
    clock_bar(tip_x, tip_y, tip_x + 1.0f, tip_y + 6.0f, 4.0f, 1.0f, jaw, 1, 3);     /* the hooked tooth */
    clock_dot(-7.0f, 2.0f, METAL_STEEL, TONE_GLINT, 0, 2);
    shape_end(renderer, cx, floor_y - 12, CLOCK_INK, 0);
    if (state == 1) {                                              /* the flash of brass that warns */
        static const int k_ray[4][2] = { { 0, -1 }, { 1, -1 }, { 1, 0 }, { -1, -1 } };
        for (int i = 0; i < 4; i++) {
            for (int u = 3; u < 6; u++) {
                fill_square(renderer, 0xfff4bc, cx + 9 + k_ray[i][0] * u, floor_y - 23 + k_ray[i][1] * u, 1);
            }
        }
    } else if (snapped) {
        for (int i = 0; i < 5; i++) {
            fill_square(renderer, i < 2 ? 0xffffff : 0xffc34a, cx + 11 + i * 2, floor_y - 11 - (i * 3) % 7, 1);
        }
    }
}

void draw_clock_pawl(SDL_Renderer *renderer, const ClockMachine *pawl, int origin_x)
{
    draw_clock_pawl_at(renderer, origin_x + to_pixel(pawl->x), to_pixel(pawl->y), clock_pawl_state(pawl));
}
