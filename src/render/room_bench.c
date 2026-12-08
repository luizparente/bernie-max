/*
 * room_bench.c - The dark wooden bench along the table: a thick seat, an apron under it, and an
 *   X of wood at each end with a rail between.
 */
#include "render/room_painters.h"

#include "render/room_colors.h"

static void cross(const RoomPen *pen, int x)
{
    pen_stroke(pen, x, 10, x + 16, pen->h - 2, 4, WOOD);
    pen_stroke(pen, x + 16, 10, x, pen->h - 2, 4, WOOD_LO);
    pen_stroke(pen, x + 1, 10, x + 17, pen->h - 2, 1, WOOD_HI);
    pen_box(pen, x - 2, pen->h - 3, 21, 3, WOOD_LO);                        /* the foot */
    pen_run(pen, x - 2, x + 18, pen->h - 3, WOOD);
    pen_run(pen, x - 2, x + 18, pen->h - 1, WOOD_DK);
}

void room_bench_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    pen_box(pen, 10, pen->h - 11, w - 20, 4, WOOD_LO);                      /* the rail between the ends */
    pen_run(pen, 10, w - 11, pen->h - 11, WOOD);
    cross(pen, 12);
    cross(pen, w - 29);
    pen_box(pen, 0, 0, w, 7, WOOD);                                         /* the seat */
    pen_box(pen, 0, 0, w, 2, WOOD_HI);
    pen_col(pen, w - 1, 0, 6, WOOD_HI);
    pen_col(pen, 0, 1, 6, WOOD_LO);
    pen_run(pen, 0, w - 1, 6, WOOD_LO);
    pen_speckle(pen, 1, 2, w - 2, 4, WOOD_LO, 22, 0xbe9cu);
    pen_box(pen, 4, 7, w - 8, 4, WOOD_LO);                                  /* the apron */
    pen_run(pen, 4, w - 5, 7, WOOD_DK);
}
