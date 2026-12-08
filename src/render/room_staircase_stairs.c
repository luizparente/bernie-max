/*
 * room_staircase_stairs.c - The staircase's body, seen from its open side: eight steps, each a light grey carpet over
 *   honey oak, standing on a diagonal oak stringer, and under it all the boxed-in white closet with the skirting
 *   board running into it. The banister that stands on the steps is its own piece (room_staircase_banister.c).
 *
 * The geometry comes from world/room_staircase.h, so what he can stand on is what is painted: step i's tread is at
 * y = floor - STEP * (i + 1) and is one STEP wide, the same as the solid blocks.
 */
#include "render/room_staircase_painters.h"

#include "render/paint.h"
#include "render/room_staircase_colors.h"
#include "world/room_staircase.h"

#define CARPET_H 6              /* the thickness of the carpet on a tread */
#define STRINGER_GAP 26         /* from the line of the nosings down to the top of the stringer board */
#define STRINGER_H 12           /* the board's depth */
#define CLOSET_SHADE 34         /* how far the stair's shadow reaches down the closet */
#define BOARD_H 8               /* the skirting board */

/* The top of the stringer board at column x (the piece's own): a diagonal, one pixel up for every pixel along. */
static int board_top(const RoomPen *pen, int x)
{
    return pen->h - STAIRCASE_STEP - x + STRINGER_GAP;
}

static void closet(const RoomPen *pen)
{
    for (int x = 0; x < pen->w; x++) {
        const int from = board_top(pen, x) + STRINGER_H;
        for (int y = from < 0 ? 0 : from; y < pen->h; y++) {
            const int depth = y - from;
            pen_dot(pen, x, y, HALL_WALL_LO);
            if (depth < CLOSET_SHADE && bayer4(pen->wx + x, pen->wy + y) < (CLOSET_SHADE - depth) * 14 / CLOSET_SHADE) {
                pen_dot(pen, x, y, HALL_WALL_DK);                       /* the stair's shadow on the closet's wall */
            }
        }
    }
    pen_box(pen, 0, pen->h - BOARD_H, pen->w, BOARD_H, HALL_SKIRT);      /* the skirting board runs under the stairs */
    pen_box(pen, 0, pen->h - BOARD_H, pen->w, 2, HALL_SKIRT_HI);
    pen_box(pen, 0, pen->h - 2, pen->w, 2, HALL_SKIRT_LO);
}

static void stringer(const RoomPen *pen)
{
    for (int x = 0; x < pen->w; x++) {
        const int top = board_top(pen, x);
        pen_dot(pen, x, top, OAK_HI);
        for (int k = 1; k < STRINGER_H - 1; k++) {
            pen_dot(pen, x, top + k, k == STRINGER_H - 2 ? OAK_DK : OAK_LO);
        }
        pen_dot(pen, x, top + STRINGER_H - 1, OAK_DK);
    }
    for (int x = 0; x < pen->w; x += 3) {                               /* the grain along the board */
        pen_dot(pen, x, board_top(pen, x) + 3 + (x / 3) % 4, OAK);
    }
}

/* One step: the oak wedge between the carpet and the stringer, and the carpet on the tread. */
static void step(const RoomPen *pen, int i)
{
    const int x = i * STAIRCASE_STEP;
    const int top = pen->h - (i + 1) * STAIRCASE_STEP;
    for (int dx = 0; dx < STAIRCASE_STEP; dx++) {
        const int from = top + CARPET_H;
        const int to = board_top(pen, x + dx);
        pen_box(pen, x + dx, from, 1, to - from, OAK);
        pen_dot(pen, x + dx, from, OAK_DK);                             /* the carpet's shadow on the oak */
        if (to - from > 3) {
            pen_dot(pen, x + dx, to - 1, OAK_LO);
        }
    }
    pen_col(pen, x, top + CARPET_H, board_top(pen, x) - 1, OAK_DK);     /* the riser's edge, dark; the next one's light beside it */
    pen_col(pen, x + 1, top + CARPET_H + 1, board_top(pen, x + 1) - 2, OAK_HI);

    pen_box(pen, x, top, STAIRCASE_STEP, CARPET_H, CARPET);             /* the carpet: pale, lit on its top, deep at its foot */
    pen_speckle(pen, x, top, STAIRCASE_STEP, CARPET_H, CARPET_LO, 44, 0xca4u + (uint32_t)i);
    pen_speckle(pen, x, top, STAIRCASE_STEP, CARPET_H, CARPET_HI, 12, 0xca5u + (uint32_t)i);
    pen_run(pen, x, x + STAIRCASE_STEP - 1, top, CARPET_HI);
    pen_run(pen, x, x + STAIRCASE_STEP - 1, top + CARPET_H - 1, CARPET_LO);
    pen_col(pen, x, top + 1, top + CARPET_H - 2, CARPET_LO);            /* the rounded front of the carpet */
}

void room_staircase_stairs_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    closet(pen);
    stringer(pen);
    for (int i = 0; i < STAIRCASE_STEPS; i++) {
        step(pen, i);
    }
}
