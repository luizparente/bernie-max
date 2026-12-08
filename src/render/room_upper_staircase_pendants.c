/*
 * room_upper_staircase_pendants.c - The cluster of three black wire-cage pendant lights hanging from the landing's ceiling
 *   at three different heights, a warm bulb glowing in each. Each bulb is a light that blinks softly (draw_room does the
 *   blinking, see pen_light) and throws a warm pool, banded and dithered, on the ceiling and the wall around it.
 */
#include "render/room_upper_staircase_painters.h"

#include <math.h>

#include "render/paint.h"
#include "render/room_colors.h"
#include "render/room_upper_staircase_colors.h"

#define CEILING_Y 10            /* where the ceiling ends and the cords start (the wall painter's lip) */
#define HALO_REACH 38.0f        /* how far a bulb's warm pool reaches */
#define HALO_LEVELS 3           /* bands of light in it */
#define HALO_BAND 42            /* how much of the light each band adds, of 256 */

typedef struct Pendant {
    int cx;                     /* its cord, in the piece */
    int top;                    /* where its cage starts (the cord's length) */
    int w;                      /* the cage: a wire diamond w wide and h tall */
    int h;
} Pendant;

/* Three, at three heights: a small one high on the left, the big one lowest in the middle, a medium one at the right. */
static const Pendant k_pendants[3] = {
    { 56, 30, 14, 20 },
    { 82, 50, 18, 26 },
    { 110, 38, 16, 22 },
};

/* The warm pool a bulb at (bx, by) throws: the pixels under it are mixed towards the bulb's light. */
static void halo(const RoomPen *pen, int bx, int by)
{
    for (int y = CEILING_Y; y < pen->h; y++) {
        for (int x = 0; x < pen->w; x++) {
            const float dx = (float)(x - bx);
            const float dy = (float)(y - by) * 1.15f;
            const float f = 1.0f - sqrtf(dx * dx + dy * dy) / HALO_REACH;
            if (f <= 0.0f) {
                continue;
            }
            const int level = dither_level(f * (float)HALO_LEVELS, pen->wx + x, pen->wy + y);
            if (level > 0) {
                pen_dot(pen, x, y, rgb_mix(pen_peek(pen, x, y), US_BULB_WARM, level * HALO_BAND));
            }
        }
    }
}

/* One pendant: its cord and canopy, the wire cage (a diamond with a second one inside it and a belt round the middle), the bulb in it. */
static void pendant(const RoomPen *pen, const Pendant *p)
{
    const int mid = p->top + p->h / 2;
    const int left = p->cx - p->w / 2;
    const int right = p->cx + p->w / 2;
    pen_col(pen, p->cx, CEILING_Y, p->top, BLACK);                              /* the cord */
    pen_box(pen, p->cx - 3, CEILING_Y - 2, 7, 3, BLACK_HI);                     /* the canopy against the ceiling */
    pen_run(pen, p->cx - 3, p->cx + 3, CEILING_Y, BLACK_LO);

    pen_line(pen, p->cx, p->top, right, mid, BLACK);                            /* the outer diamond */
    pen_line(pen, right, mid, p->cx, p->top + p->h, BLACK);
    pen_line(pen, p->cx, p->top + p->h, left, mid, BLACK);
    pen_line(pen, left, mid, p->cx, p->top, BLACK);
    pen_line(pen, p->cx, p->top, p->cx + p->w / 4, mid, BLACK_HI);              /* the inner wires, lit on the right */
    pen_line(pen, p->cx + p->w / 4, mid, p->cx, p->top + p->h, BLACK_HI);
    pen_line(pen, p->cx, p->top, p->cx - p->w / 4, mid, BLACK_LO);
    pen_line(pen, p->cx - p->w / 4, mid, p->cx, p->top + p->h, BLACK_LO);
    pen_run(pen, left, right, mid, BLACK);                                      /* the belt */
    pen_disc(pen, p->cx, mid, 2, 2, US_BULB_HOT, US_BULB);                      /* the bulb */
    pen_dot(pen, p->cx, mid, US_BULB_HOT);
    pen_light(pen, p->cx, mid, US_BULB);
    pen_box(pen, p->cx - 1, p->top - 2, 3, 3, BLACK_HI);                        /* the cap where the cord meets the cage */
}

void room_upper_staircase_pendants_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    for (int i = 0; i < 3; i++) {
        halo(pen, k_pendants[i].cx, k_pendants[i].top + k_pendants[i].h / 2);
    }
    for (int i = 0; i < 3; i++) {
        pendant(pen, &k_pendants[i]);
    }
}
