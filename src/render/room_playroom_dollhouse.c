/*
 * room_playroom_dollhouse.c - The little dolls' house: a cottage with a flat red roof, cream walls, a blue door with a
 *   brass knob, two windows with white shutters and flower boxes, and a pink heart under the eave.
 */
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

static void window(const RoomPen *pen, int x, int y)
{
    pen_box(pen, x, y, 12, 11, WHITE);
    pen_box(pen, x + 2, y + 2, 8, 7, 0x9fd4f0);
    pen_dot(pen, x + 2, y + 2, WHITE_HI);
    pen_col(pen, x + 6, y + 2, y + 8, WHITE);                            /* the glazing bar */
    pen_box(pen, x - 2, y + 2, 2, 7, BLACK_LO);                          /* the shutters */
    pen_box(pen, x + 12, y + 2, 2, 7, BLACK_LO);
    pen_box(pen, x, y + 9, 12, 3, BIRCH_LO);                             /* the flower box and its flowers */
    pen_dot(pen, x + 2, y + 8, DOT_PINK);
    pen_dot(pen, x + 6, y + 8, GOLD_HI);
    pen_dot(pen, x + 9, y + 8, DOT_PINK);
}

void room_playroom_dollhouse_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    /* The walls, and the roof with an eave and rows of tiles. */
    pen_box(pen, 2, 6, pen->w - 4, pen->h - 6, CREAM);
    pen_col(pen, pen->w - 3, 7, pen->h - 1, CREAM_HI);
    pen_col(pen, 2, 7, pen->h - 1, CREAM_LO);
    pen_box(pen, 0, 0, pen->w, 7, RED);
    pen_run(pen, 0, pen->w - 1, 0, RED_HI);
    pen_run(pen, 0, pen->w - 1, 6, RED_LO);
    for (int x = 2; x < pen->w; x += 6) {
        pen_col(pen, x, 1, 5, RED_LO);
    }
    pen_dot(pen, 30, 8, DOT_PINK);                                       /* the heart under the eave */
    pen_dot(pen, 32, 8, DOT_PINK);
    pen_run(pen, 30, 33, 9, DOT_PINK);
    pen_run(pen, 31, 32, 10, DOT_PINK);
    /* The windows, and the door in the middle with its knob. */
    window(pen, 10, 12);
    window(pen, 42, 12);
    pen_box(pen, 27, 14, 10, pen->h - 14, 0x4d8bc9);
    pen_run(pen, 27, 36, 14, 0x7db4e8);
    pen_col(pen, 27, 15, pen->h - 1, 0x356aa0);
    pen_box(pen, 33, 24, 2, 2, BRASS);
    pen_run(pen, 2, pen->w - 3, pen->h - 1, CREAM_DK);                   /* the step */
}
