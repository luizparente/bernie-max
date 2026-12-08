/*
 * room_runner.c - The plaid runner down the table (red, black and green, with cream lines), and
 *   its two ends hanging over the ends of the table, fringed.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

/* The tartan's colour at x: a repeat of 24 pixels. */
static uint32_t tartan(int x, bool lit)
{
    const int m = x % 24;
    if (m == 3 || m == 4) {
        return BLACK_LO;
    }
    if (m == 12 || m == 13) {
        return PINE_LO;
    }
    if (m >= 16 && m < 22) {
        return lit ? PINE : PINE_LO;
    }
    if (m == 9) {
        return CREAM;
    }
    return lit ? RED : RED_LO;
}

void room_runner_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    /* The top: 3 rows thick as seen edge on, lit, with a dark row under it. */
    for (int x = 0; x < w; x++) {
        pen_box(pen, x, 0, 1, 3, tartan(x, true));
        pen_dot(pen, x, 0, rgb_mix(tartan(x, true), WHITE_HI, 60));
        pen_dot(pen, x, 3, rgb_mix(tartan(x, false), BLACK_DK, 140));
        if ((x / 3) % 2 == 0) {
            pen_dot(pen, x, 1, rgb_mix(tartan(x, true), BLACK_LO, 60));     /* the weave */
        }
    }
    /* The two ends, hanging in front of the table's ends. */
    for (int side = 0; side < 2; side++) {
        const int x0 = side == 0 ? 0 : w - 8;
        for (int i = 0; i < 8; i++) {
            pen_box(pen, x0 + i, 3, 1, 14, tartan(x0 + i + 6, side == 1));
        }
        pen_col(pen, side == 0 ? x0 : x0 + 7, 3, 16, BLACK_DK);
        for (int i = 0; i < 8; i += 2) {                                   /* the fringe */
            pen_box(pen, x0 + i, 17, 1, 3, CREAM);
            pen_dot(pen, x0 + i, 19, CREAM_LO);
        }
    }
}
