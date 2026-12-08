/*
 * room_upper_staircase_carpet.c - The strip he walks on: pale grey carpet (flecked with darker and lighter tufts),
 *   and along its front the strip of honey oak floor with its plank seams.
 */
#include "render/room_upper_staircase_painters.h"

#include "render/paint.h"
#include "render/room_upper_staircase_colors.h"

#define OAK_H 8                 /* the oak edge at the front */
#define PLANK_W 48              /* a plank of it */

void room_upper_staircase_carpet_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int carpet_h = pen->h - OAK_H;
    pen_ramp(pen, 0, 0, pen->w, carpet_h, US_CARPET_HI, US_CARPET_LO, 5);        /* lit at the back, darker towards the viewer */
    pen_speckle(pen, 0, 0, pen->w, carpet_h, US_CARPET_DK, 12, 0xca21u);
    pen_speckle(pen, 0, 0, pen->w, carpet_h, US_CARPET_HI, 22, 0xca22u);
    pen_run(pen, 0, pen->w - 1, 0, US_CARPET_LO);                                  /* where it tucks under the skirting board */

    /* The oak: a dark seam where the carpet ends, a lit edge, boards laid along it with a seam every few pixels. */
    pen_box(pen, 0, carpet_h, pen->w, OAK_H, US_OAK);
    pen_run(pen, 0, pen->w - 1, carpet_h, US_OAK_DK);
    pen_run(pen, 0, pen->w - 1, carpet_h + 1, US_OAK_HI);
    pen_run(pen, 0, pen->w - 1, pen->h - 1, US_OAK_LO);
    for (int x = 0; x < pen->w; x += PLANK_W) {
        const int shift = (int)(hash2(x, 0, 0xca23u) % 3u) * 5;
        pen_col(pen, x + shift, carpet_h + 2, pen->h - 2, US_OAK_LO);
        pen_speckle(pen, x, carpet_h + 2, PLANK_W, OAK_H - 3, US_OAK_HI, 26, 0xca24u + (uint32_t)x);
        pen_speckle(pen, x, carpet_h + 2, PLANK_W, OAK_H - 3, US_OAK_LO, 30, 0xca25u + (uint32_t)x);
    }
}
