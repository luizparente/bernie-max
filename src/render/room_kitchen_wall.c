/*
 * room_kitchen_wall.c - The kitchen's painted wall (a pale cool grey, lit from the ceiling lights), the white ceiling
 *   above it and the white skirting board under it.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

#define CEILING_H 10
#define BOARD_H 7

void room_kitchen_wall_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    pen_ramp(pen, 0, CEILING_H, pen->w, pen->h - CEILING_H, KW_HI, KW_LO, 6);
    pen_box(pen, 0, 0, pen->w, CEILING_H - 1, KW_CEIL);                 /* the ceiling, and its shaded edge */
    pen_run(pen, 0, pen->w - 1, CEILING_H - 1, KW_CEIL_LO);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, pen->wy + CEILING_H) < 7) {
            pen_dot(pen, x, CEILING_H, KW_DK);
        }
    }
    const int top = pen->h - BOARD_H;                                   /* the skirting board */
    pen_box(pen, 0, top, pen->w, BOARD_H, BOARD);
    pen_run(pen, 0, pen->w - 1, top, BOARD_HI);
    pen_run(pen, 0, pen->w - 1, top + 1, BOARD_HI);
    pen_box(pen, 0, pen->h - 2, pen->w, 2, BOARD_LO);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, pen->wy + top - 1) < 6) {
            pen_dot(pen, x, top - 1, KW_DK);
        }
    }
}
