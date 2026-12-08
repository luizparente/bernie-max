/*
 * room_bedroom_table.c - The small black bedside table: a top slab (the line he stands on, 3 tiles up), a drawer with
 *   a round pull, an open cubby under it with a shelf, and a plinth. It is one solid block of 2 x 3 tiles.
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

void room_bedroom_table_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;

    pen_box(pen, 0, 0, w, h, BLACK);
    pen_ramp(pen, 1, 5, w - 2, h - 5, BLACK, BLACK_LO, 3);
    /* The top slab: it overhangs a little, lit along its edge. */
    pen_box(pen, 0, 0, w, 5, BLACK_HI);
    pen_run(pen, 0, w - 1, 0, 0x8c88a0);
    pen_run(pen, 0, w - 1, 4, BLACK_LO);
    /* The drawer, and its pull. */
    pen_box(pen, 3, 7, w - 6, 13, BLACK);
    pen_run(pen, 3, w - 4, 7, BLACK_HI);
    pen_col(pen, w - 4, 7, 19, BLACK_HI);
    pen_run(pen, 3, w - 4, 19, BLACK_DK);
    pen_col(pen, 3, 8, 19, BLACK_LO);
    pen_disc(pen, w / 2, 13, 1, 1, 0xb5b2c6, BLACK_HI);
    /* The cubby under it: dark inside, with a shelf and a book. */
    pen_box(pen, 3, 22, w - 6, 17, BLACK_DK);
    pen_run(pen, 3, w - 4, 22, BLACK_LO);
    pen_run(pen, 3, w - 4, 30, BLACK_HI);
    pen_run(pen, 3, w - 4, 31, BLACK_LO);
    pen_box(pen, 5, 24, 6, 6, 0x5a3c5c);
    pen_col(pen, 5, 24, 29, 0x7a5c7e);
    pen_box(pen, w - 10, 33, 6, 6, 0x2f6b76);
    /* The plinth and its shadow line. */
    pen_box(pen, 0, h - 8, w, 8, BLACK_LO);
    pen_run(pen, 0, w - 1, h - 8, BLACK);
    pen_run(pen, 0, w - 1, h - 1, BLACK_DK);
    pen_col(pen, w - 1, 5, h - 2, BLACK_HI);
}
