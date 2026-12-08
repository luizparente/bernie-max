/*
 * room_cup.c - A red party cup on the table: wider at the rim than at the foot, a white lip and
 *   a ridge round it.
 */
#include "render/room_painters.h"

#include "render/room_colors.h"

void room_cup_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int h = pen->h;
    for (int y = 0; y < h; y++) {
        const int inset = y * 3 / h;                                       /* narrower towards the foot */
        pen_run(pen, inset, pen->w - 1 - inset, y, RED);
        pen_dot(pen, pen->w - 1 - inset, y, RED_HI);
        pen_dot(pen, pen->w - 2 - inset, y, RED_HI);
        pen_dot(pen, inset, y, RED_LO);
    }
    pen_run(pen, 0, pen->w - 1, 0, WHITE);                                 /* the lip */
    pen_run(pen, 0, pen->w - 2, 1, RED_HI);
    pen_run(pen, 1, pen->w - 2, 5, RED_LO);                                /* the ridge */
    pen_run(pen, 2, pen->w - 3, h - 1, RED_LO);                            /* the foot */
}
