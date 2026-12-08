/*
 * room_bedroom_shelf.c - The floating white wall shelf over the bed: a board with a lit top edge (the line he stands
 *   on, if he jumps up to it), three small brackets under it and the slim white rod that hangs from its middle.
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_bedroom_colors.h"

#define BOARD_H 6

static void bracket(const RoomPen *pen, int x)
{
    pen_box(pen, x, BOARD_H, 2, 8, WF_LO);                               /* the arm down the wall */
    pen_col(pen, x + 1, BOARD_H, BOARD_H + 7, WF);
    pen_line(pen, x + 2, BOARD_H + 7, x + 5, BOARD_H, WF_LO);            /* the strut under the board */
}

void room_bedroom_shelf_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;

    pen_box(pen, 0, 0, w, BOARD_H, WF);                                  /* the board */
    pen_run(pen, 0, w - 1, 0, WF_HI);
    pen_run(pen, 0, w - 1, 1, WF_HI);
    pen_run(pen, 0, w - 1, BOARD_H - 2, WF_LO);
    pen_run(pen, 0, w - 1, BOARD_H - 1, WF_DK);
    pen_col(pen, w - 1, 0, BOARD_H - 1, WF_HI);
    pen_col(pen, 0, 1, BOARD_H - 1, WF_LO);
    bracket(pen, 14);
    bracket(pen, w - 22);
    pen_box(pen, w / 2 - 1, BOARD_H, 2, pen->h - BOARD_H, WF);           /* the rod that hangs from its middle */
    pen_col(pen, w / 2, BOARD_H, pen->h - 1, WF_HI);
    pen_col(pen, w / 2 - 1, BOARD_H, pen->h - 1, WF_LO);
}
