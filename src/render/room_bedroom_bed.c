/*
 * room_bedroom_bed.c - The white platform bed, made: a low white plinth with a dark toe-kick, and on it the mattress
 *   under the pale blue-grey duvet (a lattice of little diamonds, a lit top, a hem), with a pink-peach throw folded
 *   over the foot as a deliberate accent. The top of the mattress is the line he walks along (2 tiles up, y 0 of the
 *   piece), the plinth is the tile below it.
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_bedroom_colors.h"

#define DUVET_H 16              /* the mattress and its duvet; the plinth is the 16 below */
#define LATTICE 8               /* the diamonds are 8 pixels across */
#define UNDER 0x4d4857          /* the dark of the toe-kick */

/* The diamonds: a lattice of diagonal lines in the duvet's shade, a pale dot in the middle of each. */
static void diamonds(const RoomPen *pen, int x0, int x1, int y0, int y1)
{
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            const int a = (x + y) % LATTICE;
            const int b = (x - y + 8 * LATTICE) % LATTICE;
            if (a == 0 || b == 0) {
                pen_dot(pen, x, y, rgb_mix(DV_LO, DV_DK, 120));
            } else if (a == LATTICE / 2 && b == LATTICE / 2) {
                pen_dot(pen, x, y, DV_HI);
            }
        }
    }
}

/* The folded throw: a band over the front of the duvet near the foot, folded in three, knitted, with a fringe. */
static void throw_blanket(const RoomPen *pen, int x, int w)
{
    pen_box(pen, x, 3, w, DUVET_H - 3, PC);
    pen_box(pen, x, 3, w, 3, PC_HI);                                    /* the fold along the top */
    pen_run(pen, x, x + w - 1, 6, PC_LO);
    pen_run(pen, x, x + w - 1, 11, PC_LO);                              /* the second fold */
    pen_run(pen, x, x + w - 1, 12, PC_HI);
    pen_col(pen, x + w - 1, 3, DUVET_H - 2, PC_HI);
    pen_col(pen, x, 3, DUVET_H - 2, PC_LO);
    for (int y = 7; y < 11; y++) {                                      /* the knit: a diagonal weave */
        for (int i = x + 1; i < x + w - 1; i++) {
            if ((i + y) % 3 == 0) {
                pen_dot(pen, i, y, PC_LO);
            }
        }
    }
    for (int i = x + 1; i < x + w - 1; i += 2) {                        /* the fringe, a thread every other pixel */
        pen_dot(pen, i, DUVET_H - 1, PC_DK);
        pen_dot(pen, i + 1, DUVET_H - 1, PC_LO);
    }
}

void room_bedroom_bed_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;

    /* The plinth under the mattress: white, inset, with the dark of the toe-kick at its foot. */
    pen_box(pen, 6, DUVET_H, w - 12, h - DUVET_H, WF);
    pen_box(pen, 6, DUVET_H, w - 12, 2, WF_DK);                         /* the shadow the mattress casts on it */
    pen_run(pen, 6, w - 7, DUVET_H + 2, WF_LO);
    pen_col(pen, w - 7, DUVET_H + 2, h - 1, WF_HI);
    pen_col(pen, 6, DUVET_H + 2, h - 1, WF_LO);
    pen_box(pen, 8, h - 4, w - 16, 4, UNDER);
    pen_run(pen, 8, w - 9, h - 5, WF_LO);

    /* The duvet: lit on top and on its right, shaded on its left, hemmed at the foot. */
    pen_round(pen, 0, 0, w, DUVET_H, DV);
    pen_ramp(pen, 1, 1, w - 2, DUVET_H - 2, DV_HI, DV_LO, 4);
    diamonds(pen, 2, w - 3, 3, DUVET_H - 4);
    pen_run(pen, 2, w - 3, 0, DV_HI);
    pen_run(pen, 1, w - 2, 1, DV_HI);
    pen_col(pen, w - 1, 2, DUVET_H - 3, DV_HI);
    pen_col(pen, 0, 2, DUVET_H - 3, DV_DK);
    pen_run(pen, 2, w - 3, DUVET_H - 2, DV_DK);                         /* the hem */
    pen_run(pen, 3, w - 4, DUVET_H - 1, DV_DK);
    throw_blanket(pen, w - 64, 44);
}
