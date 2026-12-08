/*
 * room_kitchen_air_fryer.c - The black dual-drawer air fryer on the counter: a rounded body, a dark display with
 *   its lit buttons at the top, two drawers each with a steel handle, vents on the lid. A block he hops.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

void room_kitchen_air_fryer_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    pen_round(pen, 0, 0, w, h - 1, BLACK_LO);                            /* the body */
    pen_run(pen, 2, w - 3, 0, BLACK_HI);                                 /* the lit lid edge */
    pen_col(pen, w - 1, 2, h - 3, BLACK);
    pen_col(pen, 0, 2, h - 3, BLACK_DK);
    for (int x = 4; x < w - 4; x += 3) {                                 /* the vents on the lid */
        pen_dot(pen, x, 1, BLACK_DK);
    }
    pen_box(pen, 3, 3, w - 6, 3, BLACK_DK);                              /* the display */
    pen_dot(pen, 5, 4, 0x4de3c8);
    pen_dot(pen, 7, 4, 0xffd23f);
    pen_dot(pen, w - 6, 4, 0xf2493b);
    pen_col(pen, w / 2, 6, h - 2, BLACK_DK);                             /* the seam between the drawers */
    pen_box(pen, 3, 7, w / 2 - 5, 5, BLACK);                             /* the two drawer fronts */
    pen_box(pen, w / 2 + 2, 7, w / 2 - 5, 5, BLACK);
    pen_run(pen, 3, w / 2 - 3, 7, BLACK_HI);
    pen_run(pen, w / 2 + 2, w - 4, 7, BLACK_HI);
    pen_run(pen, 5, w / 2 - 5, 10, KSS_LO);                              /* and their steel handles */
    pen_run(pen, w / 2 + 4, w - 6, 10, KSS_LO);
    pen_run(pen, 2, w - 3, h - 1, BLACK_DK);                             /* the feet */
}
