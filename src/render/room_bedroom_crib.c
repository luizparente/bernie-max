/*
 * room_bedroom_crib.c - The white wooden baby crib: a top rail 2 tiles up (the line he walks along, y 8 of the piece),
 *   spindles under it with the pink bedding and the cream sheet showing through, a pink pillow peeking over the rail,
 *   a taller head end at the left, and a dark gap under the bottom rail down to the floor.
 */
#include "render/room_bedroom_painters.h"

#include "render/paint.h"
#include "render/room_bedroom_colors.h"

#define RAIL_Y 8                /* the top rail's top: the walking line */
#define RAIL_H 5
#define POST_W 6
#define FOOT_Y 31               /* the bottom rail */
#define UNDER 0x4d4857          /* the dark under the crib */

/* A turned spindle: two pixels wide, lit on its right. */
static void spindle(const RoomPen *pen, int x)
{
    pen_box(pen, x, RAIL_Y + RAIL_H, 2, FOOT_Y - RAIL_Y - RAIL_H, WF);
    pen_col(pen, x + 1, RAIL_Y + RAIL_H, FOOT_Y - 1, WF_HI);
    pen_col(pen, x, RAIL_Y + RAIL_H, FOOT_Y - 1, WF_LO);
}

void room_bedroom_crib_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;

    /* The dark under it, and what lies in it: a cream sheet, a pink blanket, a pink pillow. */
    pen_box(pen, POST_W, FOOT_Y + 5, w - 2 * POST_W, h - FOOT_Y - 5, UNDER);
    pen_box(pen, POST_W, RAIL_Y + RAIL_H, w - 2 * POST_W, FOOT_Y - RAIL_Y - RAIL_H, 0xefe6dc);
    pen_ramp(pen, 36, RAIL_Y + RAIL_H, w - 36 - POST_W, FOOT_Y - RAIL_Y - RAIL_H, PK_HI, PK_LO, 4);
    for (int x = 40; x < w - POST_W - 2; x += 8) {                          /* the blanket's quilting */
        pen_col(pen, x, RAIL_Y + RAIL_H, FOOT_Y - 1, PK);
    }
    pen_box(pen, POST_W, FOOT_Y - 4, w - 2 * POST_W, 4, 0xc9bdb4);          /* the mattress's shade */
    pen_round(pen, 12, RAIL_Y - 5, 26, 15, PK);                             /* the pillow, over the rail */
    pen_run(pen, 14, 34, RAIL_Y - 5, PK_HI);
    pen_col(pen, 37, RAIL_Y - 3, RAIL_Y + 8, PK_HI);
    pen_col(pen, 12, RAIL_Y - 3, RAIL_Y + 8, PK_LO);
    pen_run(pen, 14, 34, RAIL_Y + 9, PK_LO);
    pen_line(pen, 18, RAIL_Y - 2, 31, RAIL_Y - 2, PK_LO);                   /* its crease */

    /* The spindles, and the rails across them. */
    for (int x = POST_W + 3; x < w - POST_W - 2; x += 6) {
        spindle(pen, x);
    }
    pen_box(pen, POST_W, RAIL_Y, w - 2 * POST_W, RAIL_H, WF);
    pen_run(pen, POST_W, w - POST_W - 1, RAIL_Y, WF_HI);
    pen_run(pen, POST_W, w - POST_W - 1, RAIL_Y + RAIL_H - 1, WF_LO);
    pen_box(pen, POST_W, FOOT_Y, w - 2 * POST_W, 5, WF);
    pen_run(pen, POST_W, w - POST_W - 1, FOOT_Y, WF_HI);
    pen_run(pen, POST_W, w - POST_W - 1, FOOT_Y + 4, WF_DK);

    /* The posts at the ends: the head end (at the left) is a taller panel, the foot end a plain post with a ball. */
    pen_round(pen, 0, 1, POST_W + 4, h - 1, WF);
    pen_col(pen, POST_W + 3, 2, h - 3, WF_HI);
    pen_col(pen, 0, 3, h - 3, WF_LO);
    pen_run(pen, 2, POST_W + 1, 1, WF_HI);
    pen_box(pen, 3, 12, POST_W - 2, 16, WF_LO);                               /* the head panel's inset */
    pen_box(pen, w - POST_W, RAIL_Y - 3, POST_W, h - RAIL_Y + 3, WF);
    pen_col(pen, w - 1, RAIL_Y - 2, h - 2, WF_HI);
    pen_col(pen, w - POST_W, RAIL_Y - 2, h - 2, WF_LO);
    pen_disc(pen, w - POST_W / 2 - 1, RAIL_Y - 4, 2, 2, WF_HI, WF_LO);
    pen_run(pen, 0, w - 1, h - 1, WF_DK);                                  /* the feet on the carpet */
}
