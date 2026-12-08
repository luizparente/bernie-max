/*
 * room_playroom_truck.c - The toy fire truck, parked on the carpet and facing right: a red body with a white stripe, a
 *   ladder on top, a cab with a blue window and a little siren light, three black wheels.
 */
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

static void wheel(const RoomPen *pen, int cx)
{
    pen_disc(pen, cx, 12, 3, 3, BLACK, BLACK_LO);
    pen_dot(pen, cx, 12, BLACK_HI);                                           /* the hub */
}

void room_playroom_truck_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    /* The body, from the back to the cab: red, a white stripe, a darker belly. */
    pen_round(pen, 1, 4, 29, 9, RED);
    pen_run(pen, 2, 28, 4, RED_HI);
    pen_box(pen, 2, 8, 27, 2, WHITE);
    pen_run(pen, 2, 28, 12, RED_LO);
    /* The cab: lower than the ladder, a window and a headlight. */
    pen_round(pen, 30, 3, 17, 10, RED);
    pen_run(pen, 31, 45, 3, RED_HI);
    pen_box(pen, 34, 5, 8, 4, 0x9fd4f0);
    pen_dot(pen, 34, 5, WHITE_HI);
    pen_box(pen, 45, 9, 2, 2, GOLD_HI);                                       /* the headlight */
    pen_run(pen, 31, 46, 12, RED_LO);
    /* The ladder along the roof of the body: two rails and rungs. */
    pen_run(pen, 3, 27, 1, BLACK_HI);
    pen_run(pen, 3, 27, 3, BLACK_HI);
    for (int x = 5; x < 27; x += 4) {
        pen_dot(pen, x, 2, BLACK_HI);
    }
    /* The siren on the cab's roof, which glows. */
    pen_box(pen, 38, 1, 3, 2, GOLD);
    pen_light(pen, 39, 1, 0xff6a3a);
    wheel(pen, 9);
    wheel(pen, 21);
    wheel(pen, 38);
}
