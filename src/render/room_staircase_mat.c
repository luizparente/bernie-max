/*
 * room_staircase_mat.c - The black door mat lying on the floor in front of the front door: a dark rubbery body with a
 *   lighter trim, a scatter of fibres, and ribs across it.
 */
#include "render/room_staircase_painters.h"

#include "render/room_staircase_colors.h"

void room_staircase_mat_paint(const RoomPen *pen, int variant)
{
    pen_round(pen, 0, 0, pen->w, pen->h, BLACK);                                /* the trim */
    pen_round(pen, 1, 1, pen->w - 2, pen->h - 2, BLACK_LO);                     /* the body */
    for (int y = 3; y < pen->h - 2; y += 3) {
        pen_run(pen, 3, pen->w - 4, y, BLACK);                                  /* the ribs */
    }
    pen_speckle(pen, 1, 1, pen->w - 2, pen->h - 2, BLACK_HI, 26, 0x3a7u + (uint32_t)variant);
    pen_run(pen, 2, pen->w - 3, 0, BLACK_HI);                                   /* the lit back edge */
    pen_run(pen, 2, pen->w - 3, pen->h - 1, BLACK_DK);                          /* the shaded front */
}
