/*
 * room_gift.c - A present at the foot of the tree, each as tall as the block he can stand on:
 *   white with a red ribbon (variant 0), red with a white one (1), a small white one (2).
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

/* A box in `hi`/`mid`/`lo` (lit top and right edges, a shaded foot and left) with a ribbon and its bow. */
static void box(const RoomPen *pen, uint32_t hi, uint32_t mid, uint32_t lo, uint32_t ribbon,
                uint32_t ribbon_hi, uint32_t ribbon_lo)
{
    const int w = pen->w;
    const int h = pen->h;
    pen_box(pen, 0, 0, w, h, mid);
    pen_run(pen, 0, w - 1, 0, hi);
    pen_col(pen, w - 1, 0, h - 1, hi);
    pen_col(pen, 0, 1, h - 1, lo);
    pen_run(pen, 1, w - 1, h - 1, lo);
    const int rx = w / 2 - 1;                                           /* the ribbon down the middle */
    pen_box(pen, rx, 0, 3, h, ribbon);
    pen_col(pen, rx + 2, 0, h - 1, ribbon_hi);
    pen_col(pen, rx, 1, h - 1, ribbon_lo);
    pen_run(pen, 0, w - 1, h / 2, ribbon);                              /* ...and across */
    pen_run(pen, 1, w - 2, h / 2 + 1, ribbon_lo);
    pen_box(pen, rx - 2, 1, 7, 3, ribbon);                              /* the bow, on the front */
    pen_dot(pen, rx - 2, 1, ribbon_lo);
    pen_dot(pen, rx + 4, 1, ribbon_hi);
    pen_box(pen, rx, 2, 3, 2, ribbon_lo);
}

void room_gift_paint(const RoomPen *pen, int variant)
{
    if (variant == 1) {
        box(pen, RED_HI, RED, RED_LO, WHITE, WHITE_HI, WHITE_LO);
        return;
    }
    box(pen, WHITE_HI, WHITE, WHITE_LO, RED, RED_HI, RED_LO);
    if (variant == 0) {                                                 /* snowflakes on the wrapping */
        for (int x = 4; x < pen->w - 4; x += 7) {
            if (x < pen->w / 2 - 3 || x > pen->w / 2 + 3) {
                pen_dot(pen, x, 8, SNOW);
                pen_dot(pen, x - 1, 8, SNOW_LO);
                pen_dot(pen, x + 1, 8, SNOW_LO);
                pen_dot(pen, x, 7, SNOW_LO);
                pen_dot(pen, x, 9, SNOW_LO);
            }
        }
    }
}
