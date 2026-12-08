/*
 * room_staircase_plant.c - The small plant on the dresser: slim green leaves fanning out of a cream pot.
 */
#include "render/room_staircase_painters.h"

#include "render/room_staircase_colors.h"

void room_staircase_plant_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int pot = pen->h - 9;
    static const int k_tip[5][2] = { { 1, 8 }, { 4, 3 }, { 8, 0 }, { 12, 3 }, { 14, 8 } };
    for (int i = 0; i < 5; i++) {                                   /* the leaves: a dark one behind a bright one, each */
        pen_stroke(pen, 8, pot + 1, k_tip[i][0], k_tip[i][1], 2, i % 2 == 0 ? PINE_LO : PINE);
        pen_line(pen, 8, pot, k_tip[i][0] + 1, k_tip[i][1], i % 2 == 0 ? PINE : PINE_HI);
    }
    pen_box(pen, 2, pot, 12, 2, CREAM_HI);                          /* the pot: a rim, then a body that narrows */
    pen_run(pen, 2, 13, pot + 1, CREAM_LO);
    pen_box(pen, 3, pot + 2, 10, 7, CREAM);
    pen_col(pen, 12, pot + 2, pot + 8, CREAM_HI);
    pen_col(pen, 3, pot + 2, pot + 8, CREAM_LO);
    pen_run(pen, 4, 11, pot + 8, CREAM_DK);
    pen_run(pen, 4, 11, pot + 2, WICKER_DK);                         /* the soil */
}
