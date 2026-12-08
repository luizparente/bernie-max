/*
 * room_kitchen_mat.c - The black rubber mat at the door: a ribbed surface (rows of fine ridges), a lit upper edge,
 *   a shaded foot, corners cut a pixel. It lies on the floor, so he runs over it.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

void room_kitchen_mat_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    pen_round(pen, 0, 0, w, h, BLACK_LO);
    for (int y = 1; y < h - 1; y += 2) {                                 /* the ribs */
        pen_run(pen, 2, w - 3, y, BLACK_DK);
    }
    pen_run(pen, 2, w - 3, 0, BLACK);                                    /* the lit edge */
    pen_run(pen, 1, w - 2, 1, BLACK_HI);
    pen_run(pen, 2, w - 3, h - 1, BLACK_DK);
    pen_speckle(pen, 2, 2, w - 4, h - 4, BLACK, 40, 0x3a71u);
}
