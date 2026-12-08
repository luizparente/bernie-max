/*
 * room_kitchen_cup.c - The red cup on the counter: a tapering body with a pale rim and a lit side. Only painted
 *   (6 x 7 px, too small to be a block): he walks in front of it.
 */
#include "render/room_kitchen_painters.h"

#include "render/room_kitchen_colors.h"

void room_kitchen_cup_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    for (int y = 0; y < h; y++) {                                        /* the cup narrows towards its foot */
        const int inset = y * 2 / h;
        pen_run(pen, inset, w - 1 - inset, y, RED);
        pen_dot(pen, w - 2 - inset, y, RED_HI);
        pen_dot(pen, inset, y, RED_LO);
    }
    pen_run(pen, 0, w - 1, 0, WHITE_HI);                                 /* the rim */
}
