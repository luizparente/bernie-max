/*
 * room_upper_staircase_wall.c - The landing's wall: warm grey-beige (the living room's is a cool grey), the pale textured
 *   ceiling above it (speckled like popcorn) and the white skirting board under it.
 */
#include "render/room_upper_staircase_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"
#include "render/room_upper_staircase_colors.h"

#define CEILING_H 12            /* the ceiling's strip, to the lip where it meets the wall */
#define BOARD_H 8               /* the skirting board */

void room_upper_staircase_wall_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    /* The wall: a little lighter up under the ceiling, a little darker towards the carpet. */
    pen_ramp(pen, 0, CEILING_H, pen->w, pen->h - CEILING_H, US_WALL_HI, US_WALL_LO, 6);
    pen_speckle(pen, 0, CEILING_H, pen->w, pen->h - CEILING_H, US_WALL_LO, 5, 0x75a1u);    /* a little grain in the paint */

    /* The ceiling: pale, with a texture of light and dark specks, a shaded lip and the shadow it casts on the wall. */
    pen_box(pen, 0, 0, pen->w, CEILING_H - 2, US_CEIL);
    pen_speckle(pen, 0, 0, pen->w, CEILING_H - 2, US_CEIL_HI, 70, 0x75a2u);
    pen_speckle(pen, 0, 0, pen->w, CEILING_H - 2, US_CEIL_LO, 60, 0x75a3u);
    pen_box(pen, 0, CEILING_H - 2, pen->w, 1, US_CEIL_LO);
    pen_box(pen, 0, CEILING_H - 1, pen->w, 1, US_WALL_DK);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, pen->wy + CEILING_H) < 7) {
            pen_dot(pen, x, CEILING_H, US_WALL_DK);
        }
    }

    /* The skirting board: a lit top edge, a white face, a shaded foot and a shadow on the wall above it. */
    const int top = pen->h - BOARD_H;
    pen_box(pen, 0, top, pen->w, BOARD_H, BOARD);
    pen_box(pen, 0, top, pen->w, 2, BOARD_HI);
    pen_box(pen, 0, pen->h - 2, pen->w, 2, BOARD_LO);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, pen->wy + top - 1) < 6) {
            pen_dot(pen, x, top - 1, US_WALL_DK);
        }
    }
}
