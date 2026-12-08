/*
 * room_ceiling_light.c - A recessed light in the ceiling and the warm pool of light it throws on
 *   the wall: bands of colour, dithered where they meet (never a smooth gradient).
 */
#include "render/room_painters.h"

#include <math.h>

#include "render/paint.h"
#include "render/room_colors.h"

#define POOL_HALF_W 46.0f       /* the pool's reach sideways... */
#define POOL_REACH 92.0f        /* ...and down the wall */
#define POOL_LEVELS 4           /* bands of light */
#define POOL_BAND 24            /* how much of the light each band adds, of 256 */

/* Warms the pixel under (x, y) of the pen by the light the pool gives it there, 0 (none) .. 1. */
static void warm(const RoomPen *pen, int x, int y, float strength, uint32_t light)
{
    const int level = dither_level(strength * (float)POOL_LEVELS, pen->wx + x, pen->wy + y);
    if (level > 0) {
        pen_dot(pen, x, y, rgb_mix(pen_peek(pen, x, y), light, level * POOL_BAND));
    }
}

void room_ceiling_light_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int cx = pen->w / 2;
    for (int y = 11; y < pen->h; y++) {
        for (int x = 0; x < pen->w; x++) {
            const float u = (float)(x - cx) / POOL_HALF_W;
            const float v = (float)(y - 8) / POOL_REACH;
            const float f = 1.0f - sqrtf(u * u + v * v);
            if (f > 0.0f) {
                warm(pen, x, y, f, LIGHT_WARM);
            }
        }
    }
    /* The fixture: a dark ring, and the lamp in it. */
    pen_disc(pen, cx, 8, 9, 2, CEIL_HI, CEIL_DK);
    pen_disc(pen, cx, 8, 6, 1, LIGHT_HOT, LIGHT_WARM);
    pen_run(pen, cx - 4, cx + 4, 8, LIGHT_HOT);
}
