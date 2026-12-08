/*
 * room_playroom_wall.c - The playroom's wall: warm beige-grey, scattered with small polka-dot decals in muted pink,
 *   mustard, teal and grey; a ceiling with a stippled texture above it, and a skirting board under it.
 */
#include "render/paint.h"
#include "render/room_playroom_painters.h"

#define CEILING_H 11            /* the ceiling's strip */
#define BOARD_H 8               /* the skirting board */
#define CELL 30                 /* the decals sit one to a cell of this size, in about three cells of five */

/* A decal, w x h pixels: a little oval, its lower edge a touch darker. */
static void dot(const RoomPen *pen, int x, int y, int w, int h, uint32_t body, uint32_t shade)
{
    pen_round(pen, x, y, w, h, body);
    pen_run(pen, x + 1, x + w - 2, y + h - 1, shade);
    pen_dot(pen, x, y + h - 2, shade);
}

void room_playroom_wall_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    static const uint32_t k_body[4] = { DOT_PINK, DOT_MUSTARD, DOT_TEAL, DOT_GREY };
    static const uint32_t k_shade[4] = { DOT_PINK_LO, DOT_MUSTARD_LO, DOT_TEAL_LO, DOT_GREY_LO };
    static const int k_w[4] = { 5, 4, 6, 5 };
    static const int k_h[4] = { 4, 4, 5, 5 };

    /* The wall: lighter under the ceiling, darker towards the floor. */
    pen_ramp(pen, 0, CEILING_H, pen->w, pen->h - CEILING_H, PR_WALL_HI, PR_WALL_LO, 5);

    /* The decals, one cell at a time: whether, where in the cell, how big and what colour all come from a hash of the cell. */
    const int top = CEILING_H + 8;
    const int bottom = pen->h - BOARD_H - 5;
    for (int cy = top / CELL; cy * CELL < bottom; cy++) {
        for (int cx = 0; cx * CELL < pen->w; cx++) {
            const uint32_t h = hash2(cx, cy, 0xd075u);
            const int x = cx * CELL + (int)(h & 15u) + 3;
            const int y = cy * CELL + (int)((h >> 4) & 15u) + 3;
            const int size = (int)((h >> 16) & 3u);
            if ((h >> 8) % 5u < 3u && y >= top && y + 6 <= bottom && x + 6 <= pen->w) {
                const int colour = (int)((h >> 12) & 3u);
                dot(pen, x, y, k_w[size], k_h[size], k_body[colour], k_shade[colour]);
            }
        }
    }

    /* The ceiling: pale, stippled like popcorn, a shadowed lip where it meets the wall. */
    pen_box(pen, 0, 0, pen->w, CEILING_H - 1, PR_CEIL);
    pen_speckle(pen, 0, 0, pen->w, CEILING_H - 2, PR_CEIL_LO, 46, 0xce11u);
    pen_speckle(pen, 0, 0, pen->w, CEILING_H - 2, PR_CEIL_HI, 40, 0xce12u);
    pen_box(pen, 0, CEILING_H - 1, pen->w, 1, PR_WALL_DK);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, pen->wy + CEILING_H) < 7) {
            pen_dot(pen, x, CEILING_H, PR_WALL_LO);
        }
    }

    /* The skirting board: a lit top edge, a pale face, a shaded foot, and a shadow on the wall above it. */
    const int board = pen->h - BOARD_H;
    pen_box(pen, 0, board, pen->w, BOARD_H, PR_BOARD);
    pen_box(pen, 0, board, pen->w, 2, PR_BOARD_HI);
    pen_box(pen, 0, pen->h - 2, pen->w, 2, PR_BOARD_LO);
    for (int x = 0; x < pen->w; x++) {
        if (bayer4(pen->wx + x, pen->wy + board - 1) < 6) {
            pen_dot(pen, x, board - 1, PR_WALL_DK);
        }
    }
}
