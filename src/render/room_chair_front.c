/*
 * room_chair_front.c - A black chair seen from the front, pushed in behind the table: a curved top
 *   rail, slats down the back, the seat and four legs.
 */
#include "render/room_painters.h"

#include "render/room_colors.h"

#define SEAT_Y 56               /* the seat's top: 32 pixels up from the floor, like the chairs at the ends */

void room_chair_front_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    /* The back posts, a lit edge on their right. */
    for (int i = 0; i < 2; i++) {
        const int x = i == 0 ? 4 : w - 8;
        pen_box(pen, x, 2, 4, SEAT_Y, BLACK);
        pen_col(pen, x + 3, 2, SEAT_Y, BLACK_HI);
        pen_col(pen, x, 2, SEAT_Y, BLACK_LO);
    }
    /* The slats between them. */
    for (int x = 12; x < w - 10; x += 6) {
        pen_box(pen, x, 12, 3, SEAT_Y - 12, BLACK);
        pen_col(pen, x + 2, 12, SEAT_Y - 1, BLACK_HI);
    }
    /* The top rail, curved over, with its highlight. */
    pen_round(pen, 3, 0, w - 6, 9, BLACK);
    pen_run(pen, 5, w - 6, 0, BLACK_HI);
    pen_run(pen, 4, w - 5, 1, BLACK_HI);
    pen_run(pen, 4, w - 5, 8, BLACK_LO);
    /* The seat, its apron and its legs. */
    pen_round(pen, 2, SEAT_Y, w - 4, 7, BLACK);
    pen_run(pen, 3, w - 4, SEAT_Y, BLACK_HI);
    pen_box(pen, 4, SEAT_Y + 7, w - 8, 4, BLACK_LO);
    for (int i = 0; i < 2; i++) {
        const int x = i == 0 ? 4 : w - 8;
        pen_box(pen, x, SEAT_Y + 11, 4, h - SEAT_Y - 11, BLACK);
        pen_col(pen, x + 3, SEAT_Y + 11, h - 1, BLACK_HI);
        pen_col(pen, x, SEAT_Y + 11, h - 1, BLACK_LO);
    }
    pen_run(pen, 8, w - 9, h - 14, BLACK_LO);                               /* a stretcher between the legs */
}
