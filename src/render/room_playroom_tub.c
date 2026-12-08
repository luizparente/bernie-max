/*
 * room_playroom_tub.c - The big light-blue storage tub on top of the cubby unit: a wide lid, ribbed sides narrowing to the
 *   base, and a dark blue latch at each end.
 */
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

void room_playroom_tub_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    /* The body, a little narrower at the foot, with a rib of shade across it. */
    pen_box(pen, 2, 5, pen->w - 4, pen->h - 5, TUB);
    pen_run(pen, 2, pen->w - 3, pen->h - 1, TUB_LO);
    pen_col(pen, pen->w - 3, 5, pen->h - 2, TUB_HI);
    pen_col(pen, 2, 5, pen->h - 2, TUB_LO);
    pen_run(pen, 4, pen->w - 5, 9, TUB_LO);
    pen_run(pen, 4, pen->w - 5, 8, TUB_HI);
    /* The lid, which overhangs, its top edge lit. */
    pen_box(pen, 0, 0, pen->w, 5, TUB_HI);
    pen_run(pen, 0, pen->w - 1, 4, TUB);
    pen_run(pen, 0, pen->w - 1, 0, WHITE_HI);
    pen_speckle(pen, 1, 1, pen->w - 2, 3, WHITE_HI, 40, 0x7ab1u);
    /* The latches. */
    pen_box(pen, 5, 3, 4, 6, TUB_DK);
    pen_box(pen, pen->w - 9, 3, 4, 6, TUB_DK);
    pen_run(pen, 5, 8, 3, TUB_LO);
    pen_run(pen, pen->w - 9, pen->w - 6, 3, TUB_LO);
}
