/*
 * room_playroom_robot.c - The toy robot, white and blue: a domed head with one eye, a barrel body with blue panels and a
 *   red light, and two wide blue feet.
 */
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

#define ROBOT_BLUE 0x4d8bc9
#define ROBOT_BLUE_HI 0x7db4e8
#define ROBOT_BLUE_LO 0x356aa0

void room_playroom_robot_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    /* The dome: white with a blue cap and a blue band, the eye and the lens below it. */
    pen_disc(pen, 8, 8, 6, 6, WHITE_HI, WHITE);
    pen_box(pen, 0, 8, 16, 3, WHITE);
    pen_run(pen, 4, 11, 1, ROBOT_BLUE);
    pen_run(pen, 3, 12, 2, ROBOT_BLUE_LO);
    pen_box(pen, 6, 5, 4, 3, BLACK_DK);
    pen_dot(pen, 7, 6, RED_HI);
    pen_box(pen, 11, 6, 2, 2, ROBOT_BLUE);
    pen_run(pen, 1, 14, 9, ROBOT_BLUE_LO);
    /* The body: a white barrel with blue panels, a grey strip and a red light. */
    pen_box(pen, 1, 11, 14, 17, WHITE);
    pen_col(pen, 14, 11, 27, WHITE_HI);
    pen_col(pen, 1, 11, 27, WHITE_LO);
    pen_box(pen, 4, 13, 8, 4, ROBOT_BLUE);
    pen_run(pen, 4, 11, 13, ROBOT_BLUE_HI);
    pen_box(pen, 4, 19, 8, 5, ROBOT_BLUE_LO);
    pen_box(pen, 5, 20, 6, 1, BLACK_LO);
    pen_dot(pen, 10, 15, RED_HI);
    pen_run(pen, 2, 13, 25, WHITE_DK);
    /* The feet. */
    pen_box(pen, 0, 28, 16, 4, ROBOT_BLUE);
    pen_run(pen, 0, 15, 28, ROBOT_BLUE_HI);
    pen_run(pen, 0, 15, 31, ROBOT_BLUE_LO);
}
