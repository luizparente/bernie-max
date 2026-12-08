/*
 * room_bedroom_wall.c - The bedroom's wall: grey-taupe, a little lighter under the ceiling light and darker towards the
 *   carpet, the rough "popcorn" ceiling above it (flecks of light and shade), and the white skirting board under it.
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_bedroom_colors.h"

#define CEILING_H 14            /* the ceiling's strip, to the lip where it meets the wall */
#define BOARD_H 8               /* the skirting board */

void room_bedroom_wall_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;

    /* The wall, and a little grain in its paint. */
    pen_ramp(pen, 0, CEILING_H, w, pen->h - CEILING_H, BW_HI, BW_LO, 6);
    pen_speckle(pen, 0, CEILING_H, w, pen->h - CEILING_H, BW_LO, 3, 0xbd01u);
    pen_speckle(pen, 0, CEILING_H, w, pen->h - CEILING_H, BW_HI, 3, 0xbd02u);

    /* The ceiling: pale, rough all over, with a lit lip where it meets the wall and a shadow cast under it. */
    pen_box(pen, 0, 0, w, CEILING_H - 2, CE);
    pen_speckle(pen, 0, 0, w, CEILING_H - 2, CE_HI, 56, 0xbd03u);
    pen_speckle(pen, 0, 0, w, CEILING_H - 2, CE_LO, 40, 0xbd04u);
    pen_box(pen, 0, CEILING_H - 2, w, 1, CE_HI);
    pen_box(pen, 0, CEILING_H - 1, w, 1, CE_LO);
    for (int x = 0; x < w; x++) {
        if (bayer4(pen->wx + x, pen->wy + CEILING_H) < 8) {
            pen_dot(pen, x, CEILING_H, BW_DK);
        }
        if (bayer4(pen->wx + x, pen->wy + CEILING_H + 1) < 6) {
            pen_dot(pen, x, CEILING_H + 1, BW_DK);
        }
    }

    /* The skirting board: a lit top edge, a white face, a shaded foot and a shadow on the wall above it. */
    const int top = pen->h - BOARD_H;
    pen_box(pen, 0, top, w, BOARD_H, WF);
    pen_box(pen, 0, top, w, 2, WF_HI);
    pen_box(pen, 0, pen->h - 2, w, 2, WF_LO);
    for (int x = 0; x < w; x++) {
        if (bayer4(pen->wx + x, pen->wy + top - 1) < 7) {
            pen_dot(pen, x, top - 1, BW_DK);
        }
    }
}
