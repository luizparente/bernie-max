/*
 * room_kitchen_coffee_maker.c - The coffee maker: a black machine standing at the right with its head reaching over, a
 *   glass pot with coffee in it (a black lid and handle) on the warming plate, and a green light on. A block.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

void room_kitchen_coffee_maker_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    pen_box(pen, w - 13, 0, 13, h, BLACK_LO);                            /* the tower */
    pen_col(pen, w - 1, 1, h - 1, BLACK);
    pen_col(pen, w - 13, 1, h - 1, BLACK_DK);
    pen_run(pen, w - 13, w - 1, 0, BLACK_HI);
    pen_box(pen, 2, 0, w - 13, 4, BLACK_LO);                             /* the head over the pot */
    pen_run(pen, 2, w - 14, 0, BLACK_HI);
    pen_run(pen, 2, w - 14, 3, BLACK_DK);
    pen_box(pen, 0, h - 3, w - 11, 3, BLACK);                            /* the warming plate */
    pen_run(pen, 0, w - 12, h - 3, BLACK_HI);
    pen_box(pen, 4, 5, 11, 8, 0xd2e4ff);                                 /* the glass pot */
    pen_box(pen, 5, 8, 9, 5, 0x5a3320);                                  /* the coffee in it, and its level */
    pen_run(pen, 5, 13, 8, 0x7d4a2c);
    pen_col(pen, 12, 5, 7, 0xffffff);                                    /* the glass catching the light */
    pen_box(pen, 3, 4, 13, 2, BLACK);                                    /* the lid, and the handle at the left */
    pen_col(pen, 2, 5, 11, BLACK);
    pen_col(pen, 1, 6, 10, BLACK_HI);
    pen_dot(pen, w - 5, 8, 0x4de3c8);                                    /* the light */
    pen_run(pen, w - 8, w - 3, 11, BLACK_HI);                            /* the knob */
}
