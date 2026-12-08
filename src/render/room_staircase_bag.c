/*
 * room_staircase_bag.c - The black handbag on the dresser: a soft body with a lit shoulder, a small gold clasp, and
 *   its two handles standing up.
 */
#include "render/room_staircase_painters.h"

#include "render/room_staircase_colors.h"

void room_staircase_bag_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    pen_line(pen, 5, 5, 6, 1, BLACK_HI);                            /* the handles: two arches, the near one lit */
    pen_run(pen, 6, 12, 0, BLACK_HI);
    pen_line(pen, 13, 1, 14, 5, BLACK_HI);
    pen_line(pen, 7, 5, 8, 2, BLACK_LO);
    pen_run(pen, 8, 11, 2, BLACK_LO);
    pen_line(pen, 11, 2, 12, 5, BLACK_LO);
    pen_round(pen, 0, 5, pen->w, pen->h - 5, BLACK);                /* the body */
    pen_run(pen, 2, pen->w - 3, 5, BLACK_HI);
    pen_col(pen, pen->w - 2, 7, pen->h - 3, BLACK_HI);
    pen_run(pen, 2, pen->w - 3, pen->h - 1, BLACK_DK);
    pen_run(pen, 1, pen->w - 2, 7, BLACK_LO);                       /* the fold of the flap */
    pen_box(pen, pen->w / 2 - 1, 7, 2, 2, GOLD);                    /* the clasp */
    pen_dot(pen, pen->w / 2, 7, GOLD_HI);
}
