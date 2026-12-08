/*
 * room_floor.c - The grey wooden planks Bernie walks on: a strip of boards that run along the
 *   room, lighter at the wall, each its own shade, with the joints staggered.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

#define PLANK_H 8               /* four boards deep */
#define PLANK_LEN 112           /* the boards' length, staggered a quarter at each row */

static uint32_t board_colour(int board, int row)
{
    static const uint32_t k_shade[4] = { FLOOR_HI, FLOOR, FLOOR, FLOOR_LO };
    const uint32_t base = k_shade[row];
    const int tweak = (int)(hash2(board, row, 0xf10au) % 5u) - 2;       /* each board its own */
    return rgb_mix(base, tweak < 0 ? FLOOR_LO : FLOOR_HI, tweak < 0 ? -tweak * 22 : tweak * 22);
}

void room_floor_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    for (int row = 0; row < pen->h / PLANK_H; row++) {
        const int y = row * PLANK_H;
        const int shift = row * (PLANK_LEN / 4);
        for (int x = 0; x < pen->w; x++) {
            const int board = (x + shift) / PLANK_LEN;
            pen_box(pen, x, y + 1, 1, PLANK_H - 1, board_colour(board, row));
            pen_dot(pen, x, y, FLOOR_DK);                               /* the seam between rows */
            if ((x + shift) % PLANK_LEN == 0) {
                pen_col(pen, x, y, y + PLANK_H - 1, FLOOR_DK);            /* the joint */
            }
        }
        pen_speckle(pen, 0, y + 2, pen->w, PLANK_H - 3, FLOOR_LO, 9, 0xa17u + (uint32_t)row);   /* grain */
        pen_speckle(pen, 0, y + 1, pen->w, PLANK_H - 2, FLOOR_HI, 6, 0xb29u + (uint32_t)row);
    }
    /* The lip of the floor under his feet: a bright edge, and the wall's shadow behind it. */
    pen_box(pen, 0, 0, pen->w, 1, FLOOR_HI);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, 3) < 9) {
            pen_dot(pen, x, 1, FLOOR_LO);
        }
    }
}
