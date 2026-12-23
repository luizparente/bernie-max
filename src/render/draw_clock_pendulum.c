/*
 * draw_clock_pendulum.[ch] - See draw_clock_pendulum.h.
 */
#include "render/draw_clock_pendulum.h"

#include <math.h>

#include "core/mathutil.h"
#include "render/clock_art.h"
#include "render/clock_paint.h"
#include "render/draw_util.h"
#include "render/shape_canvas.h"

#define SWING       CLOCK_PENDULUM_SWING
#define TAU         6.2831853f
#define BOB_RADIUS  CLOCK_PENDULUM_BOB

static void bob(SDL_Renderer *renderer, int cx, int cy, bool ride)
{
    shape_begin((int)BOB_RADIUS + 8);
    clock_disc(0.0f, 0.0f, BOB_RADIUS, METAL_BRASS, 5, 0);
    clock_disc(0.0f, 0.0f, BOB_RADIUS - 4.0f, METAL_GOLD, 4, 1);
    clock_disc(0.0f, 0.0f, BOB_RADIUS - 7.0f, METAL_BRONZE, 3, 2);
    for (int i = 0; i < 12; i++) {                                  /* the twelve hours, engraved round the face */
        const float a = TAU * (float)i / 12.0f;
        clock_dot(cosf(a) * (BOB_RADIUS - 2.3f), sinf(a) * (BOB_RADIUS - 2.3f), METAL_BRASS, TONE_DEEP, 2, 0);
    }
    clock_bar(0.0f, 0.0f, -1.0f, -5.0f, 1.6f, 1.0f, METAL_CREAM, 1, 2);
    clock_bar(0.0f, 0.0f, 3.5f, 1.0f, 1.6f, 1.0f, METAL_CREAM, 1, 2);
    clock_dot(0.0f, 0.0f, METAL_CRIMSON, TONE_LIT, 0, 2);
    for (int i = 0; i < 4; i++) {                                   /* the shine on its upper right */
        clock_dot(6.0f + (float)i, -11.0f + (float)i, METAL_GOLD, TONE_GLINT, 0, 0);
    }
    if (ride) {                                                     /* a flat teal cap: stand here */
        clock_box(-BOB_RADIUS - 2.0f, -BOB_RADIUS - 4.0f, BOB_RADIUS + 2.0f, -BOB_RADIUS + 1.0f, METAL_BRONZE, 2, 3);
        clock_box(-BOB_RADIUS - 2.0f, -BOB_RADIUS - 4.0f, BOB_RADIUS + 2.0f, -BOB_RADIUS - 1.0f, METAL_TEAL, 1, 3);
    } else {                                                        /* a finial under it */
        clock_disc(0.0f, BOB_RADIUS + 2.0f, 2.6f, METAL_BRONZE, 6, 4);
    }
    shape_end(renderer, cx, cy, CLOCK_INK, 0);
}

void draw_clock_pendulum(SDL_Renderer *renderer, const ClockMachine *p, int origin_x)
{
    const int px = origin_x + to_pixel(p->x);
    const int py = to_pixel(p->y);
    const int steps = (int)(p->size * SWING * 2.0f);                /* a sample a pixel, so the dashes are solid strokes */
    for (int i = 0; i <= steps; i++) {                              /* the arc it sweeps, dashed in old gold: the timing can be read before it arrives */
        const float a = -SWING + 2.0f * SWING * (float)i / (float)steps;
        if (i % 11 < 5) {
            fill_square(renderer, 0xa87c34, px + (int)lroundf(sinf(a) * p->size), py + (int)lroundf(cosf(a) * p->size), 1);
        }
    }
    for (int side = -1; side <= 1; side += 2) {                     /* a mark where the swing turns */
        const int x = px + (int)lroundf(sinf(SWING * (float)side) * p->size);
        const int y = py + (int)lroundf(cosf(SWING * (float)side) * p->size);
        fill_square(renderer, 0xffe08a, x - 1, y - 1, 3);
        fill_square(renderer, 0x3a2410, x - 1, y + 2, 3);
    }
    const float a = clock_pendulum_angle(p, 0.0f);
    const float length = p->size;
    const float s = sinf(a);
    const float c = cosf(a);
    const float moving = cosf(TAU * (p->clock / CLOCK_PENDULUM_PERIOD + p->phase));    /* which way, and how fast */
    for (int k = 1; k <= 4; k++) {                                  /* glints left behind */
        const float back = clock_pendulum_angle(p, 0.05f * (float)k);
        if (fabsf(moving) > 0.45f) {
            fill_square(renderer, k < 3 ? 0xffe9a0 : 0xc9952e, px + (int)lroundf(sinf(back) * (length - 6.0f + (float)k * 4.0f)),
                        py + (int)lroundf(cosf(back) * (length - 6.0f + (float)k * 4.0f)), k < 3 ? 2 : 1);
        }
    }
    const int bx = px + (int)lroundf(s * length);
    const int by = py + (int)lroundf(c * length);
    const float rod = length - BOB_RADIUS + 2.0f;                   /* the rod, in one or two canvases' worth */
    const float half = rod / 2.0f;
    shape_begin((int)half + 6);
    clock_bar(-s * half, -c * half, s * half, c * half, 5.0f, 5.0f, METAL_BRONZE, 2, 0);
    clock_bar(-s * half, -c * half, s * half, c * half, 1.6f, 1.6f, METAL_GOLD, 1, 0);
    for (float u = -half + 8.0f; u < half - 4.0f; u += 16.0f) {
        clock_disc(s * u, c * u, 3.6f, METAL_BRASS, 0, 1);
    }
    shape_end(renderer, px + (int)lroundf(s * half), py + (int)lroundf(c * half), CLOCK_INK, 0);
    bob(renderer, bx, by, p->dir != 0);
    shape_begin(12);                                                /* the bracket it hangs from */
    clock_box(-10.0f, -6.0f, 10.0f, -1.0f, METAL_IRON, 3, 0);
    clock_disc(0.0f, 0.0f, 5.0f, METAL_BRASS, 2, 1);
    clock_disc(0.0f, 0.0f, 2.0f, METAL_STEEL, 1, 2);
    clock_dot(-8.0f, -4.0f, METAL_STEEL, TONE_GLINT, 0, 0);
    clock_dot(7.0f, -4.0f, METAL_STEEL, TONE_GLINT, 0, 0);
    shape_end(renderer, px, py, CLOCK_INK, 0);
}
