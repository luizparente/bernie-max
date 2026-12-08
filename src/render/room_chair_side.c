/*
 * room_chair_side.c - A black chair at an end of the table, seen from the side: the back at the
 *   far end, the seat (the top of the block he can stand on, 51 pixels down this piece as it is designed, 48 x 96, and drawn at half that: the chair is 51 px tall in the room, its seat 27 down), an apron,
 *   two legs. Variant 0 faces right, variant 1 faces left. The light is from the right either way,
 *   so the shape is mirrored and the lit edge never is.
 */
#include "render/room_painters.h"

#include "render/room_colors.h"

#define SEAT_Y 51
#define POST_W 5
#define LEG_W 4

/* A vertical piece of black wood `width` wide at x, lit on its right edge and shaded on its left. */
static void wood(const RoomPen *pen, int x, int y0, int y1, int width)
{
    pen_box(pen, x, y0, width, y1 - y0 + 1, BLACK);
    pen_col(pen, x + width - 1, y0, y1, BLACK_HI);
    pen_col(pen, x, y0, y1, BLACK_LO);
}

void room_chair_side_paint(const RoomPen *pen, int variant)
{
    const int w = pen->w;
    const int h = pen->h;
    const bool flip = variant != 0;
    const int back = flip ? w - POST_W : 0;                 /* the back post's x */

    wood(pen, back, 0, SEAT_Y - 1, POST_W);                 /* the back's post */
    pen_box(pen, back - (flip ? 2 : 0), 0, POST_W + 2, 4, BLACK);          /* its top, wider */
    pen_run(pen, back - (flip ? 2 : 0) + 1, back - (flip ? 2 : 0) + POST_W, 0, BLACK_HI);
    pen_round(pen, 0, SEAT_Y, w, 7, BLACK);                 /* the seat */
    pen_run(pen, 1, w - 2, SEAT_Y, BLACK_HI);
    pen_box(pen, 3, SEAT_Y + 7, w - 6, 9, BLACK_LO);        /* the apron under it */
    pen_run(pen, 3, w - 4, SEAT_Y + 7, BLACK);
    wood(pen, 2, SEAT_Y + 16, h - 1, LEG_W);                /* the legs */
    wood(pen, w - 2 - LEG_W, SEAT_Y + 16, h - 1, LEG_W);
}
