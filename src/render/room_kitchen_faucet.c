/*
 * room_kitchen_faucet.c - The tall black gooseneck faucet: a base on the counter, a stem that climbs and bends over
 *   the sink in a high arch, a spout that points down at the basin, and a lever on its side. Black, lit along its
 *   upper edge. It stands behind him, never in his way.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

void room_kitchen_faucet_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    const int stem = w - 6;                                              /* the stem's x */
    /* the gooseneck, as a polyline of thick strokes from the base up, over, and down to the spout */
    static const int k_path[][2] = { { 0, 0 }, { 0, -22 }, { -1, -27 }, { -4, -31 }, { -8, -33 }, { -12, -33 },
                                     { -15, -31 }, { -17, -27 }, { -17, -22 } };
    int px = stem;
    int py = h - 4;
    for (int i = 1; i < (int)(sizeof k_path / sizeof k_path[0]); i++) {
        const int nx = stem + k_path[i][0];
        const int ny = h - 4 + k_path[i][1];
        pen_stroke(pen, px, py, nx, ny, 3, BLACK);
        pen_stroke(pen, px + 1, py - 1, nx + 1, ny - 1, 1, BLACK_HI);    /* the lit upper edge */
        px = nx;
        py = ny;
    }
    pen_box(pen, px - 1, py, 4, 4, BLACK_LO);                            /* the spout's head */
    pen_box(pen, px - 1, py + 3, 4, 1, BLACK_HI);
    pen_box(pen, stem - 4, h - 7, 11, 7, BLACK);                         /* the base */
    pen_run(pen, stem - 4, stem + 6, h - 7, BLACK_HI);
    pen_run(pen, stem - 4, stem + 6, h - 1, BLACK_DK);
    pen_col(pen, stem + 6, h - 7, h - 1, BLACK_LO);
    pen_box(pen, stem + 1, h - 15, 6, 2, BLACK);                         /* the lever, pointing out */
    pen_run(pen, stem + 1, stem + 6, h - 15, BLACK_HI);
}
