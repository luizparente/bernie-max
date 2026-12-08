/*
 * room_playroom_kitchen.c - The play kitchen, sage green and white: a counter (knobs on a white panel, an oven door
 *   with its window, a cupboard, a tap) and, at its right, a tall unit with a round clock over a microwave and a fridge door.
 */
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

#define TALL_X 48               /* where the tall unit starts; the counter is to its left */
#define COUNTER_Y 16            /* the counter's top */

static void handle(const RoomPen *pen, int x, int y, int h)
{
    pen_box(pen, x, y, 2, h, BLACK_LO);
    pen_col(pen, x, y, y + h - 1, BLACK_HI);
}

static void clock_face(const RoomPen *pen, int cx, int cy)
{
    pen_disc(pen, cx, cy, 6, 6, WHITE_HI, WHITE);
    pen_run(pen, cx - 6, cx + 6, cy, WHITE);                                  /* a rim of the clock, round the face */
    pen_dot(pen, cx, cy - 5, BLACK_LO);                                       /* twelve, three, six and nine */
    pen_dot(pen, cx + 5, cy, BLACK_LO);
    pen_dot(pen, cx, cy + 5, BLACK_LO);
    pen_dot(pen, cx - 5, cy, BLACK_LO);
    pen_line(pen, cx, cy, cx, cy - 3, BLACK);                                 /* the hands */
    pen_line(pen, cx, cy, cx + 3, cy + 1, RED);
}

void room_playroom_kitchen_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    /* The tall unit: sage, with a white cap, the clock, the microwave and the fridge door. */
    pen_box(pen, TALL_X, 0, 32, 48, SAGE);
    pen_box(pen, TALL_X, 0, 32, 3, WHITE);
    pen_run(pen, TALL_X, TALL_X + 31, 0, WHITE_HI);
    pen_col(pen, TALL_X + 31, 3, 47, SAGE_HI);
    pen_col(pen, TALL_X, 3, 47, SAGE_LO);
    clock_face(pen, TALL_X + 16, 10);
    pen_box(pen, TALL_X + 4, 19, 24, 12, WHITE);                              /* the microwave */
    pen_box(pen, TALL_X + 6, 21, 15, 8, BLACK_LO);
    pen_run(pen, TALL_X + 6, TALL_X + 20, 21, BLACK);
    pen_dot(pen, TALL_X + 24, 22, RED);
    pen_dot(pen, TALL_X + 24, 25, PINE_HI);
    pen_box(pen, TALL_X + 4, 33, 24, 13, WHITE);                              /* the fridge */
    pen_run(pen, TALL_X + 4, TALL_X + 27, 33, WHITE_HI);
    pen_run(pen, TALL_X + 4, TALL_X + 27, 45, WHITE_LO);
    handle(pen, TALL_X + 7, 36, 7);

    /* The counter: a white top, a white panel with the stove's knobs, the oven and a cupboard. */
    pen_box(pen, 0, COUNTER_Y, TALL_X, 32, SAGE);
    pen_box(pen, 0, COUNTER_Y, TALL_X, 3, WHITE);
    pen_run(pen, 0, TALL_X - 1, COUNTER_Y, WHITE_HI);
    pen_run(pen, 0, TALL_X - 1, COUNTER_Y + 3, SAGE_DK);
    pen_col(pen, 0, COUNTER_Y + 3, 47, SAGE_LO);
    pen_box(pen, 3, COUNTER_Y + 5, 42, 5, WHITE);                             /* the knobs */
    for (int i = 0; i < 4; i++) {
        pen_box(pen, 7 + i * 8, COUNTER_Y + 6, 3, 3, i == 0 ? RED : BLACK_LO);
    }
    pen_box(pen, 3, COUNTER_Y + 12, 26, 18, WHITE);                           /* the oven door and its window */
    pen_box(pen, 6, COUNTER_Y + 15, 20, 9, BLACK_LO);
    pen_run(pen, 6, 25, COUNTER_Y + 15, BLACK);
    pen_run(pen, 3, 28, COUNTER_Y + 29, WHITE_LO);
    handle(pen, 8, COUNTER_Y + 12, 2);
    pen_box(pen, 32, COUNTER_Y + 12, 13, 18, WHITE);                          /* the cupboard */
    pen_run(pen, 32, 44, COUNTER_Y + 29, WHITE_LO);
    pen_box(pen, 34, COUNTER_Y + 15, 2, 4, BRASS_LO);
    /* The tap over the sink: a silver gooseneck, up from the counter and over, its spout pointing down. */
    pen_col(pen, 38, 6, COUNTER_Y - 1, WHITE_LO);
    pen_run(pen, 34, 38, 5, WHITE_HI);
    pen_col(pen, 34, 5, 8, WHITE_LO);
    pen_dot(pen, 38, 7, WHITE_HI);
}
