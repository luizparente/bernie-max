/*
 * room_playroom_piano.c - The red toy piano: an upright with a sheet of music on its stand, a row of white keys with
 *   black ones between, and two feet.
 */
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

#define KEYS_X 4                /* the keyboard's left edge, and how wide it is */
#define KEYS_W 40
#define KEYS_Y 19

void room_playroom_piano_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    static const int k_black[7] = { 7, 11, 19, 23, 27, 35, 39 };        /* the black keys: pairs and a group of three */

    /* The case: red, lit along its top and right. */
    pen_box(pen, 0, 0, pen->w, pen->h - 2, RED);
    pen_run(pen, 0, pen->w - 1, 0, RED_HI);
    pen_col(pen, pen->w - 1, 0, pen->h - 3, RED_HI);
    pen_col(pen, 0, 1, pen->h - 3, RED_LO);
    /* The music stand: a sheet of music with its staff and notes. */
    pen_box(pen, 12, 3, 24, 11, CREAM_HI);
    pen_box(pen, 12, 3, 24, 1, CREAM);
    for (int line = 0; line < 3; line++) {
        pen_run(pen, 14, 33, 6 + line * 3, CREAM_DK);
    }
    pen_box(pen, 17, 7, 2, 2, BLACK_LO);
    pen_box(pen, 24, 5, 2, 2, BLACK_LO);
    pen_box(pen, 30, 8, 2, 2, BLACK_LO);
    pen_box(pen, 4, 4, 5, 3, GOLD);                                     /* a gold knob either side */
    pen_box(pen, 39, 4, 5, 3, GOLD);
    /* The keys: a shelf, white keys, a seam between each, and the black ones. */
    pen_box(pen, KEYS_X - 2, KEYS_Y - 2, KEYS_W + 4, 2, RED_LO);
    pen_box(pen, KEYS_X, KEYS_Y, KEYS_W, 7, WHITE_HI);
    pen_run(pen, KEYS_X, KEYS_X + KEYS_W - 1, KEYS_Y + 6, WHITE_LO);
    for (int x = KEYS_X + 4; x < KEYS_X + KEYS_W; x += 4) {
        pen_col(pen, x, KEYS_Y, KEYS_Y + 6, WHITE_LO);
    }
    for (int i = 0; i < 7; i++) {
        pen_box(pen, KEYS_X + k_black[i] - 4, KEYS_Y, 2, 4, BLACK_DK);
    }
    /* The front, and the feet. */
    pen_run(pen, 0, pen->w - 1, 27, RED_LO);
    pen_box(pen, 3, pen->h - 3, 6, 3, BLACK);
    pen_box(pen, pen->w - 9, pen->h - 3, 6, 3, BLACK);
}
