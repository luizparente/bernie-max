/*
 * room_staircase_picture.c - The small abstract picture over the dresser: a pinwheel flower of four colourful
 *   petals on a pale ground, in a thin black frame.
 */
#include "render/room_staircase_painters.h"

#include "render/room_staircase_colors.h"

void room_staircase_picture_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    pen_box(pen, 0, 0, pen->w, pen->h, BLACK);                  /* the frame, and the lit edge of it */
    pen_run(pen, 0, pen->w - 1, 0, BLACK_HI);
    pen_col(pen, pen->w - 1, 0, pen->h - 1, BLACK_HI);
    pen_box(pen, 2, 2, pen->w - 4, pen->h - 4, 0xece6f6);       /* the paper */
    pen_box(pen, 2, 2, pen->w - 4, 1, 0xd9d0ec);
    pen_disc(pen, 9, 8, 3, 3, 0xffb44a, 0xd7701f);              /* the petals, turning round the middle */
    pen_disc(pen, 16, 9, 3, 3, 0xff6aa2, 0xc2306d);
    pen_disc(pen, 15, 16, 3, 3, 0xa575e0, 0x6a3fa3);
    pen_disc(pen, 8, 15, 3, 3, 0x4fd2c0, 0x2a8f86);
    pen_disc(pen, 12, 12, 2, 2, GOLD_HI, GOLD_LO);              /* the heart */
    pen_dot(pen, 12, 12, DOOR_HI);
}
