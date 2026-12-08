/*
 * room_sofa.c - The dark leather sofa: three back cushions, three seat cushions between two rolled
 *   arms, a base and small feet. The top of its seat is the line he walks along (the slab of
 *   solid blocks, the lower half of this piece, 48 pixels down it as it is designed: 192 x 96,
 *   drawn at two thirds), so the arms and the cushions all end there.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

#define SEAT_Y 48               /* the seat's top, in the piece (48 down from the top of the back) */
#define ARM_W 20
#define SEAT_H 24               /* a seat cushion */
#define ARM_RISE 8              /* how far an arm stands above the seat: its top is 20% higher than it was (its height 40 + 8) */
#define ARM_H 48

/* A leather cushion: a rounded block lit on its top and right, in shade on its left and foot, stitched. */
static void cushion(const RoomPen *pen, int x, int y, int w, int h)
{
    pen_round(pen, x, y, w, h, LEATHER);
    pen_ramp(pen, x + 1, y + 1, w - 2, h - 2, LEATHER_HI, LEATHER_LO, 4);
    pen_run(pen, x + 2, x + w - 3, y, LEATHER_HI);                      /* the lit top edge */
    pen_col(pen, x + w - 1, y + 2, y + h - 3, LEATHER_HI);              /* the lit right edge */
    pen_col(pen, x, y + 2, y + h - 3, LEATHER_DK);                      /* the shaded left edge */
    pen_run(pen, x + 2, x + w - 3, y + h - 1, LEATHER_DK);              /* the foot */
    for (int sx = x + 3; sx < x + w - 3; sx += 3) {                      /* the stitching along the top */
        pen_dot(pen, sx, y + 2, LEATHER_DK);
    }
    pen_speckle(pen, x + 1, y + 1, w - 2, h - 2, LEATHER_HI, 10, 0x5ef0u + (uint32_t)x);   /* the sheen */
}

static void arm(const RoomPen *pen, int x)
{
    const int top = SEAT_Y - ARM_RISE;
    pen_round(pen, x, top, ARM_W, ARM_H, LEATHER);
    pen_ramp(pen, x + 1, top + 1, ARM_W - 2, ARM_H - 2, LEATHER, LEATHER_LO, 4);
    pen_run(pen, x + 3, x + ARM_W - 4, top, LEATHER_HI);                /* the roll along the top */
    pen_run(pen, x + 2, x + ARM_W - 3, top + 1, LEATHER_HI);
    pen_run(pen, x + 2, x + ARM_W - 3, top + 4, LEATHER_DK);            /* where the roll ends */
    pen_col(pen, x + ARM_W - 1, top + 2, top + ARM_H - 4, LEATHER_HI);
    pen_col(pen, x, top + 2, top + ARM_H - 2, LEATHER_DK);
    for (int sy = top + 7; sy < top + ARM_H - 2; sy += 3) {                /* stitched seam down the front */
        pen_dot(pen, x + ARM_W / 2, sy, LEATHER_DK);
    }
}

void room_sofa_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;

    /* The frame behind everything: the back, in shadow. */
    pen_round(pen, ARM_W - 4, 0, w - 2 * (ARM_W - 4), SEAT_Y + 10, LEATHER_DK);

    /* Three back cushions. */
    const int back_w = (w - 2 * ARM_W + 4) / 3;
    for (int i = 0; i < 3; i++) {
        cushion(pen, ARM_W - 2 + i * back_w, 2, back_w, SEAT_Y - 2);
    }

    /* The base under the seat, in shadow, and its feet. */
    pen_box(pen, 3, SEAT_Y + SEAT_H, w - 6, 18, LEATHER_LO);
    pen_box(pen, 3, SEAT_Y + SEAT_H, w - 6, 1, LEATHER);
    pen_box(pen, 3, SEAT_Y + SEAT_H + 17, w - 6, 1, LEATHER_DK);
    for (int i = 0; i < 4; i++) {
        const int fx = i < 2 ? 6 + i * 4 : w - 12 - (i - 2) * 4;
        pen_box(pen, fx, pen->h - 6, 4, 6, BLACK_LO);
    }

    /* Three seat cushions between the arms, the top of each at the walking line. */
    const int seat_w = (w - 2 * ARM_W) / 3;
    for (int i = 0; i < 3; i++) {
        cushion(pen, ARM_W + i * seat_w, SEAT_Y, seat_w, SEAT_H);
    }
    arm(pen, 0);
    arm(pen, w - ARM_W);
}
