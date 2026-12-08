/*
 * room_table.c - The dark wooden dining table: a thick top (the beam of solid blocks, 16 pixels
 *   down from the piece's top once it is drawn at its size in the room: 27 as designed, 208 x 64), two trestle ends and a stretcher low between them, so he can walk
 *   under it.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

#define TOP_H 27                /* the top and its apron: the one row of blocks */

static void trestle(const RoomPen *pen, int x)
{
    pen_box(pen, x, TOP_H, 7, pen->h - TOP_H - 6, WOOD);                 /* the post */
    pen_col(pen, x + 6, TOP_H, pen->h - 7, WOOD_HI);
    pen_col(pen, x, TOP_H, pen->h - 7, WOOD_LO);
    pen_box(pen, x - 6, pen->h - 6, 19, 6, WOOD);                        /* the foot */
    pen_run(pen, x - 6, x + 12, pen->h - 6, WOOD_HI);
    pen_run(pen, x - 6, x + 12, pen->h - 1, WOOD_DK);
    pen_col(pen, x - 6, pen->h - 5, pen->h - 2, WOOD_LO);
    pen_stroke(pen, x + 3, TOP_H + 14, x + 15, TOP_H, 4, WOOD_LO);        /* braces up to the apron */
    pen_stroke(pen, x + 3, TOP_H + 14, x - 9, TOP_H, 4, WOOD_LO);
}

void room_table_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    /* The stretcher first, so the trestles stand in front of it. */
    pen_box(pen, 20, pen->h - 22, w - 40, 5, WOOD);
    pen_run(pen, 20, w - 21, pen->h - 22, WOOD_HI);
    pen_run(pen, 20, w - 21, pen->h - 18, WOOD_DK);
    trestle(pen, 24);
    trestle(pen, w - 31);

    /* The top: a lit upper face, the grain, and the apron in shade under it. */
    pen_box(pen, 0, 0, w, 7, WOOD);
    pen_box(pen, 0, 0, w, 2, WOOD_HI);
    pen_box(pen, 0, 2, w, 1, rgb_mix(WOOD_HI, WOOD, 128));
    pen_col(pen, w - 1, 0, 6, WOOD_HI);
    pen_col(pen, 0, 1, 6, WOOD_LO);
    pen_run(pen, 0, w - 1, 6, WOOD_LO);
    pen_speckle(pen, 1, 2, w - 2, 4, WOOD_LO, 22, 0x7ab1eu);
    for (int x = 3; x < w - 3; x += 17) {                                /* a long grain line or two */
        pen_run(pen, x, x + 6 + (int)(hash2(x, 1, 0x91u) % 6u), 3 + (int)(hash2(x, 2, 0x91u) % 3u), WOOD_LO);
    }
    pen_box(pen, 6, 7, w - 12, TOP_H - 7, WOOD_LO);                      /* the apron, set in */
    pen_run(pen, 6, w - 7, 7, WOOD_DK);
    pen_run(pen, 6, w - 7, 8, WOOD_LO);
    pen_run(pen, 6, w - 7, TOP_H - 1, WOOD_DK);
    pen_col(pen, w - 7, 8, TOP_H - 2, WOOD);
}
