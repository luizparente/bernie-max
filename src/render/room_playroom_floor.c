/*
 * room_playroom_floor.c - The light grey carpet he walks on: a short pile, flecked darker and lighter, a little lighter
 *   at the wall, and the shadow of the skirting board along its back edge.
 */
#include "render/paint.h"
#include "render/room_playroom_painters.h"

void room_playroom_floor_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    pen_ramp(pen, 0, 0, pen->w, pen->h, CARPET_HI, CARPET_LO, 4);
    pen_speckle(pen, 0, 0, pen->w, pen->h, CARPET_DK, 7, 0xca12u);               /* the pile */
    pen_speckle(pen, 0, 0, pen->w, pen->h, CARPET_HI, 16, 0xca13u);
    pen_speckle(pen, 0, 0, pen->w, pen->h, CARPET_LO, 12, 0xca14u);
    pen_box(pen, 0, 0, pen->w, 1, CARPET_HI);                                      /* the lip under his feet */
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, pen->wy + 1) < 8) {
            pen_dot(pen, x, 1, CARPET);
        }
    }
}
