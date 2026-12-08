/*
 * room_basket.c - The wicker basket at the foot of the window with the purple blanket in it, one
 *   corner of the blanket hanging over the front. The rim is 12 pixels down this piece: the top of
 *   the solid block he can stand on.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

#define RIM_Y 12

void room_basket_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    /* The wicker: little woven bricks, lit on the right. */
    pen_round(pen, 0, RIM_Y, w, h - RIM_Y, WICKER);
    for (int y = RIM_Y + 4; y < h - 1; y++) {
        for (int x = 1; x < w - 1; x++) {
            const bool brick = ((x + (y / 3 % 2) * 3) / 6) % 2 == 0;
            uint32_t rgb = brick ? WICKER : WICKER_LO;
            if (y % 3 == 2) {
                rgb = WICKER_DK;                                          /* the gap between weaves */
            } else if (x > w - 8) {
                rgb = brick ? WICKER_HI : WICKER;
            } else if (x < 7) {
                rgb = brick ? WICKER_LO : WICKER_DK;
            }
            pen_dot(pen, x, y, rgb);
        }
    }
    pen_run(pen, 2, w - 3, h - 1, WICKER_DK);                           /* the foot */
    /* The rim: a thick plait. */
    pen_box(pen, 0, RIM_Y, w, 4, WICKER_HI);
    pen_run(pen, 0, w - 1, RIM_Y + 3, WICKER_LO);
    for (int x = 2; x < w; x += 4) {
        pen_dot(pen, x, RIM_Y + 1, WICKER);
    }
    /* The blanket: a soft mound over the rim, folds in it, a corner hanging down the front. */
    for (int y = 1; y <= RIM_Y + 1; y++) {
        const int half = 21 - (RIM_Y + 1 - y) * (RIM_Y + 1 - y) / 8;
        pen_run(pen, 24 - half, 24 + half, y, (y < 4) ? PLUM_HI : PLUM);
    }
    pen_box(pen, 10, RIM_Y + 1, 15, 9, PLUM);                            /* the hanging corner */
    pen_box(pen, 10, RIM_Y + 1, 3, 9, PLUM_LO);
    pen_box(pen, 22, RIM_Y + 1, 3, 9, PLUM_HI);
    pen_run(pen, 10, 24, RIM_Y + 9, PLUM_LO);
    pen_speckle(pen, 3, 2, 42, RIM_Y, PLUM_HI, 30, 0xb1a9u);
    pen_line(pen, 8, 4, 17, 10, PLUM_LO);                                /* two folds */
    pen_line(pen, 28, 3, 36, 9, PLUM_LO);
    pen_line(pen, 29, 3, 37, 9, PLUM_HI);
    for (int x = 10; x < 25; x += 2) {                                   /* its fringe */
        pen_dot(pen, x, RIM_Y + 10, PLUM_HI);
    }
}
