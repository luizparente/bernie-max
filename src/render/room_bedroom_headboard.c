/*
 * room_bedroom_headboard.c - The bed's white headboard: a plain panel behind the pillows, lit on its top edge, with
 *   one shallow recess in its face. It stands on the mattress (its foot is the mattress's top, 2 tiles up).
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_bedroom_colors.h"

void room_bedroom_headboard_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;

    pen_round(pen, 2, 0, w - 4, h, WF);
    pen_run(pen, 4, w - 5, 0, WF_HI);
    pen_run(pen, 3, w - 4, 1, WF_HI);
    pen_col(pen, w - 3, 2, h - 1, WF_HI);
    pen_col(pen, 2, 2, h - 1, WF_LO);
    pen_box(pen, 10, 6, w - 20, h - 8, WF_LO);                             /* the recess: shaded at the top and right */
    pen_box(pen, 11, 7, w - 22, h - 9, WF);
    pen_run(pen, 11, w - 12, h - 2, WF_HI);
    pen_col(pen, 11, 7, h - 3, WF_HI);
    pen_speckle(pen, 3, 2, w - 6, h - 2, WF_LO, 2, 0xbd10u);              /* the grain of the paint */
}
