/*
 * room_bedroom_light.c - The big round LED light, flush with the ceiling: seen from the side it is a flat white
 *   disc with a lit top and a pale underside, and the soft pool of light it throws on the wall under it (bands of
 *   colour dithered where they meet, never a smooth gradient).
 */
#include "render/room_bedroom_painters.h"

#include <math.h>

#include "render/paint.h"
#include "render/room_bedroom_colors.h"

#define DISC_HALF_W 28          /* the disc's half width */
#define DISC_TOP 9              /* where it begins: inside the ceiling, so that it is flush */
#define DISC_H 7
#define POOL_HALF_W 58.0f       /* the pool's reach sideways... */
#define POOL_REACH 88.0f        /* ...and down the wall */
#define POOL_LEVELS 4           /* bands of light */
#define POOL_BAND 22            /* how much of the light each band adds, of 256 */
#define LIGHT_COLD 0xfff6e6

/* Lights the pixel under (x, y) of the pen by `strength` (0 .. 1) of the pool's light. */
static void warm(const RoomPen *pen, int x, int y, float strength)
{
    const int level = dither_level(strength * (float)POOL_LEVELS, pen->wx + x, pen->wy + y);
    if (level > 0) {
        pen_dot(pen, x, y, rgb_mix(pen_peek(pen, x, y), LIGHT_COLD, level * POOL_BAND));
    }
}

void room_bedroom_light_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int cx = pen->w / 2;
    for (int y = DISC_TOP + DISC_H; y < pen->h; y++) {
        for (int x = 0; x < pen->w; x++) {
            const float u = (float)(x - cx) / POOL_HALF_W;
            const float v = (float)(y - DISC_TOP) / POOL_REACH;
            const float f = 1.0f - sqrtf(u * u + v * v);
            if (f > 0.0f) {
                warm(pen, x, y, f);
            }
        }
    }
    /* The disc: a flat white lozenge, lit on top, a pale underside, a shadowed rim. */
    pen_round(pen, cx - DISC_HALF_W, DISC_TOP, 2 * DISC_HALF_W, DISC_H, WF_HI);
    pen_run(pen, cx - DISC_HALF_W + 2, cx + DISC_HALF_W - 3, DISC_TOP + DISC_H - 2, WF);
    pen_run(pen, cx - DISC_HALF_W + 3, cx + DISC_HALF_W - 4, DISC_TOP + DISC_H - 1, WF_LO);
    pen_dot(pen, cx - DISC_HALF_W, DISC_TOP + 2, WF_LO);
    pen_col(pen, cx - DISC_HALF_W, DISC_TOP + 1, DISC_TOP + DISC_H - 2, WF_LO);
    pen_run(pen, cx - DISC_HALF_W + 4, cx + DISC_HALF_W - 5, DISC_TOP + DISC_H, CE_HI);       /* its glow on the ceiling */
}
