/*
 * room_upper_staircase_casing.c - The white casing round a door or a doorway of the landing (shared by the doors and the
 *   doorways): a lit face with a darker outer edge and a shaded inner one, the head a little proud at the top. It is
 *   CASING_W wide on each side and at the top; the pen's box is the whole door, casing included.
 */
#include "render/room_upper_staircase_painters.h"

#include "render/room_colors.h"

void room_upper_staircase_casing_paint(const RoomPen *pen)
{
    pen_box(pen, 0, 0, pen->w, pen->h, BOARD);
    pen_run(pen, 0, pen->w - 1, 0, BOARD_LO);
    pen_run(pen, 1, pen->w - 2, 1, BOARD_HI);
    pen_col(pen, 0, 0, pen->h - 1, BOARD_LO);
    pen_col(pen, pen->w - 1, 0, pen->h - 1, BOARD_LO);
    pen_col(pen, 1, 2, pen->h - 1, BOARD_HI);
    pen_col(pen, CASING_W - 1, CASING_W - 1, pen->h - 1, BOARD_LO);                  /* the inner edges, in shade */
    pen_col(pen, pen->w - CASING_W, CASING_W - 1, pen->h - 1, BOARD_LO);
    pen_run(pen, CASING_W - 1, pen->w - CASING_W, CASING_W - 1, BOARD_LO);
}
