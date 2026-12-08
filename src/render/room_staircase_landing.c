/*
 * room_staircase_landing.c - The gallery's floor, seen from the side: the oak edge of the boards, the white boxed
 *   fascia under it, and the dithered shadow it throws on the wall (over the big door).
 */
#include "render/room_staircase_painters.h"

#include "render/paint.h"
#include "render/room_staircase_colors.h"

#define EDGE_H 6                /* the oak nosing */
#define FASCIA_H 10             /* the boxed beam under it */

void room_staircase_landing_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    pen_box(pen, 0, 0, w, EDGE_H, OAK);
    pen_run(pen, 0, w - 1, 0, OAK_HI);
    pen_run(pen, 0, w - 1, 1, OAK_HI);
    pen_run(pen, 0, w - 1, EDGE_H - 1, OAK_LO);
    pen_speckle(pen, 0, 2, w, EDGE_H - 3, OAK_LO, 30, 0x1a2du);
    pen_speckle(pen, 0, 2, w, EDGE_H - 3, OAK_HI, 20, 0x1a2eu);
    for (int x = 40; x < w; x += 96) {
        pen_col(pen, x, 2, EDGE_H - 2, OAK_DK);                                 /* the joints of the boards' ends */
    }

    pen_ramp(pen, 0, EDGE_H, w, FASCIA_H, DOOR, DOOR_LO, 4);                    /* the fascia: white, turning into shade */
    pen_run(pen, 0, w - 1, EDGE_H, DOOR_DK);
    pen_run(pen, 0, w - 1, EDGE_H + FASCIA_H - 1, DOOR_DK);
    pen_speckle(pen, 0, EDGE_H + 1, w, FASCIA_H - 2, DOOR_HI, 8, 0x1a2fu);

    for (int y = EDGE_H + FASCIA_H; y < pen->h; y++) {                          /* the shadow it throws, fading down */
        for (int x = 0; x < w; x++) {
            if (bayer4(pen->wx + x, pen->wy + y) < (pen->h - y) * 12 / (pen->h - EDGE_H - FASCIA_H)) {
                pen_dot(pen, x, y, HALL_WALL_DK);
            }
        }
    }
}
