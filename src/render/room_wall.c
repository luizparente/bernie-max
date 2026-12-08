/*
 * room_wall.c - The grey wall, the ceiling above it and the skirting board under it.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

#define CEILING_H 11            /* the ceiling's strip, to the soffit's lip */
#define BOARD_H 8               /* the skirting board */

void room_wall_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    /* The wall: a little lighter under the ceiling lights, a little darker towards the floor. */
    pen_ramp(pen, 0, CEILING_H, pen->w, pen->h - CEILING_H, WALL_HI, WALL_LO, 6);

    /* The ceiling: dark, with a lit lip where it meets the wall and a shadow cast under it. */
    pen_box(pen, 0, 0, pen->w, CEILING_H - 2, CEIL);
    pen_box(pen, 0, CEILING_H - 2, pen->w, 1, CEIL_HI);
    pen_box(pen, 0, CEILING_H - 1, pen->w, 1, CEIL_DK);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, pen->wy + CEILING_H) < 8) {
            pen_dot(pen, x, CEILING_H, WALL_DK);
        }
        if (bayer4(pen->wx + x, pen->wy + CEILING_H + 1) < 3) {
            pen_dot(pen, x, CEILING_H + 1, WALL_DK);
        }
    }

    /* The skirting board: a lit top edge, a white face, a shaded foot and a shadow on the wall. */
    const int top = pen->h - BOARD_H;
    pen_box(pen, 0, top, pen->w, BOARD_H, BOARD);
    pen_box(pen, 0, top, pen->w, 1, BOARD_HI);
    pen_box(pen, 0, top + 1, pen->w, 1, BOARD_HI);
    pen_box(pen, 0, pen->h - 2, pen->w, 2, BOARD_LO);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, pen->wy + top - 1) < 7) {
            pen_dot(pen, x, top - 1, WALL_DK);
        }
    }
}
