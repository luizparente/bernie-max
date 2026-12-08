/*
 * room_plate.c - A plate on the wall: the light switch (variant 0) or the socket (variant 1).
 */
#include "render/room_painters.h"

#include "render/room_colors.h"

void room_plate_paint(const RoomPen *pen, int variant)
{
    pen_round(pen, 0, 0, pen->w, pen->h, BOARD);
    pen_col(pen, pen->w - 1, 1, pen->h - 2, BOARD_HI);
    pen_run(pen, 1, pen->w - 2, 0, BOARD_HI);
    pen_col(pen, 0, 1, pen->h - 2, BOARD_LO);
    pen_run(pen, 1, pen->w - 2, pen->h - 1, BOARD_LO);
    if (variant == 0) {                                     /* the switch: a rocker and its shadow */
        pen_box(pen, 3, 3, 3, pen->h - 6, BOARD_HI);
        pen_box(pen, 3, pen->h / 2, 3, 2, BOARD_LO);
        pen_col(pen, 6, 3, pen->h - 4, BOARD_LO);
    } else {                                                /* the socket: two sets of two slots */
        for (int i = 0; i < 2; i++) {
            const int y = 2 + i * 5;
            pen_box(pen, 2, y, 1, 3, BLACK_LO);
            pen_box(pen, 5, y, 1, 3, BLACK_LO);
            pen_dot(pen, 4, y + 3, BLACK);
        }
    }
}
