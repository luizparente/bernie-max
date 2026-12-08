/*
 * room_staircase_wall.c - The entrance hall's wall: light grey-white, a little lighter under the ceiling and darker
 *   towards the floor, the textured (stippled) white ceiling above it, and the white skirting board under it.
 */
#include "render/room_staircase_painters.h"

#include "render/paint.h"
#include "render/room_staircase_colors.h"

#define CEILING_H 11            /* the ceiling's strip, to the lip where it meets the wall */
#define BOARD_H 8               /* the skirting board */

void room_staircase_wall_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    pen_ramp(pen, 0, CEILING_H, pen->w, pen->h - CEILING_H, HALL_WALL_HI, HALL_WALL_LO, 6);

    /* The ceiling: white and stippled, with a darker lip where it meets the wall and a shadow cast under it. */
    pen_box(pen, 0, 0, pen->w, CEILING_H - 2, HALL_CEIL);
    pen_speckle(pen, 0, 0, pen->w, CEILING_H - 2, HALL_CEIL_LO, 44, 0x5e11u);
    pen_speckle(pen, 0, 0, pen->w, CEILING_H - 2, DOOR_HI, 16, 0x5e12u);
    pen_box(pen, 0, CEILING_H - 2, pen->w, 1, HALL_CEIL_LO);
    pen_box(pen, 0, CEILING_H - 1, pen->w, 1, HALL_CEIL_DK);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, pen->wy + CEILING_H) < 8) {
            pen_dot(pen, x, CEILING_H, HALL_WALL_DK);
        }
        if (bayer4(pen->wx + x, pen->wy + CEILING_H + 1) < 3) {
            pen_dot(pen, x, CEILING_H + 1, HALL_WALL_DK);
        }
    }

    /* The skirting board: a lit top edge, a white face, a shaded foot and a shadow on the wall above it. */
    const int top = pen->h - BOARD_H;
    pen_box(pen, 0, top, pen->w, BOARD_H, HALL_SKIRT);
    pen_box(pen, 0, top, pen->w, 2, HALL_SKIRT_HI);
    pen_box(pen, 0, pen->h - 2, pen->w, 2, HALL_SKIRT_LO);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, pen->wy + top - 1) < 6) {
            pen_dot(pen, x, top - 1, HALL_WALL_DK);
        }
    }
}
