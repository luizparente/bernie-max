/*
 * room_playroom_door.c - The door at the far end, the way out: white with its casing, two tall panels over four small
 *   ones, a brass knob, and a strip of warm light under it from the hall.
 */
#include "render/paint.h"
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

#define CASING 5                /* the frame round the leaf */

/* A raised panel: a lit top and left, a shaded bottom and right, the face between. */
static void panel(const RoomPen *pen, int x, int y, int w, int h)
{
    pen_box(pen, x, y, w, h, PR_BOARD);
    pen_run(pen, x, x + w - 1, y, PR_BOARD_LO);
    pen_col(pen, x, y, y + h - 1, PR_BOARD_LO);
    pen_run(pen, x + 1, x + w - 1, y + h - 1, PR_BOARD_HI);
    pen_col(pen, x + w - 1, y + 1, y + h - 1, PR_BOARD_HI);
}

void room_playroom_door_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    pen_box(pen, 0, 0, w, h, PR_BOARD_LO);                                          /* the casing, then the leaf in it */
    pen_run(pen, 0, w - 1, 0, PR_BOARD);
    pen_box(pen, CASING, CASING, w - 2 * CASING, h - CASING, PR_BOARD);
    pen_col(pen, w - CASING - 1, CASING, h - 1, PR_BOARD_HI);
    pen_col(pen, CASING, CASING, h - 1, PR_BOARD_LO);
    pen_box(pen, CASING, CASING - 1, w - 2 * CASING, 1, PR_WALL_DK);
    const int px = CASING + 6;
    const int pw = (w - 2 * px - 4) / 2;
    panel(pen, px, 14, pw, 34);                                                  /* the two tall panels */
    panel(pen, px + pw + 4, 14, pw, 34);
    panel(pen, px, 54, pw, 16);                                                  /* and the lower four */
    panel(pen, px + pw + 4, 54, pw, 16);
    panel(pen, px, 74, pw, 16);
    panel(pen, px + pw + 4, 74, pw, 16);
    pen_box(pen, w - CASING - 7, 52, 4, 4, BRASS);                               /* the knob and its plate */
    pen_dot(pen, w - CASING - 7, 52, BRASS_HI);
    pen_box(pen, w - CASING - 6, 56, 2, 5, BRASS_LO);
    /* The warm light of the hall under the door: a strip, dithered into the carpet's shadow. */
    for (int x = CASING; x < w - CASING; x++) {
        pen_dot(pen, x, h - 1, LIGHT_WARM);
        if (bayer4(pen->wx + x, pen->wy + h - 2) < 8) {
            pen_dot(pen, x, h - 2, LIGHT_PEACH);
        }
    }
}
