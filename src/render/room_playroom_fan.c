/*
 * room_playroom_fan.c - The ceiling fan: a rod from the ceiling, a brass housing, two wooden blades seen edge on, and
 *   under it the light kit of four frosted shades. The blades stand still; the four bulbs glow and breathe (pen_light).
 */
#include "render/paint.h"
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

#define MID 44                  /* the middle of the fan, in the piece */

/* A blade, seen from the side: a long, thin slab of wood, a little thicker at its root, its tip rounded. */
static void blade(const RoomPen *pen, int x0, int x1, int y)
{
    const int lo = x0 < x1 ? x0 : x1;
    const int len = (x0 < x1 ? x1 - x0 : x0 - x1) + 1;
    pen_round(pen, lo, y, len, 4, BIRCH);
    pen_run(pen, lo + 1, lo + len - 2, y, BIRCH_HI);
    pen_run(pen, lo + 1, lo + len - 2, y + 3, BIRCH_LO);
    pen_box(pen, x0 < x1 ? x0 + 6 : x0 - 7, y - 1, 2, 6, BRASS_LO);          /* the arm it hangs from */
}

/* One shade of the light kit: a tulip of frosted glass, narrow at the arm, flaring to its mouth. */
static void shade(const RoomPen *pen, int cx, int top)
{
    pen_box(pen, cx - 1, top, 3, 2, BRASS_LO);                                /* the socket */
    pen_box(pen, cx - 2, top + 2, 5, 3, CREAM_HI);
    pen_box(pen, cx - 3, top + 5, 7, 4, CREAM_HI);
    pen_col(pen, cx - 3, top + 5, top + 8, CREAM);
    pen_col(pen, cx - 2, top + 2, top + 4, CREAM);
    pen_col(pen, cx + 3, top + 5, top + 8, WHITE_HI);
    pen_run(pen, cx - 2, cx + 2, top + 9, GOLD_HI);                           /* the lit bulb inside, peeping from the mouth */
    pen_light(pen, cx, top + 9, LIGHT_WARM);
}

void room_playroom_fan_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    /* The rod, the canopy on the ceiling and the housing. */
    pen_box(pen, MID - 1, 0, 3, 7, BRASS_LO);
    pen_col(pen, MID, 0, 6, BRASS);
    pen_box(pen, MID - 5, 0, 11, 2, BRASS);
    pen_run(pen, MID - 5, MID + 5, 0, BRASS_HI);
    pen_round(pen, MID - 9, 7, 19, 7, BRASS);
    pen_run(pen, MID - 8, MID + 8, 8, BRASS_HI);
    pen_run(pen, MID - 8, MID + 8, 13, BRASS_LO);

    /* The blades, level with the housing, one drooping a pixel more than the other (they are not quite the same). */
    blade(pen, 3, MID - 10, 8);
    blade(pen, MID + 10, 84, 9);

    /* The light kit: a cap, an arm out to each side and four shades. */
    pen_box(pen, MID - 4, 14, 9, 3, BRASS);
    pen_run(pen, MID - 4, MID + 4, 14, BRASS_HI);
    pen_run(pen, MID - 22, MID + 22, 17, BRASS_LO);
    pen_run(pen, MID - 22, MID + 22, 16, BRASS);
    static const int k_at[4] = { -22, -8, 8, 22 };
    for (int i = 0; i < 4; i++) {
        shade(pen, MID + k_at[i], 17);
    }

    /* The pull chain, with its bead. */
    pen_col(pen, MID + 1, 17, 24, BRASS_LO);
    pen_box(pen, MID, 25, 3, 3, RED);
}
