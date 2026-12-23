/*
 * room_lamp.c - The black floor lamp: a round foot, a thin pole and three heads on arms, the
 *   top one pointing up and to the left, the next out to the right, the lowest to the left
 *   (designed 40 x 160: a quarter taller than the two-headed one it was).
 */
#include "render/room_painters.h"

#include "render/room_colors.h"

/* A lamp head: a short fat stroke from the arm to its end, and its lit lens. */
static void head(const RoomPen *pen, int x0, int y0, int x1, int y1)
{
    pen_stroke(pen, x0, y0, x1, y1, 9, BLACK);
    pen_stroke(pen, x0 + 2, y0 - 2, x1 + 2, y1 - 2, 3, BLACK_HI);             /* the lit side */
    pen_stroke(pen, x0 - 3, y0 + 3, x1 - 3, y1 + 3, 3, BLACK_LO);             /* the shaded side */
    pen_disc(pen, x1, y1, 4, 4, LIGHT_WARM, LIGHT_PEACH);                      /* the lens, glowing */
    pen_disc(pen, x1 + 1, y1 - 1, 2, 2, LIGHT_HOT, LIGHT_WARM);
    pen_lamp(pen, x1, y1, LIGHT_WARM);
}

void room_lamp_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int cx = pen->w / 2;
    const int floor = pen->h - 1;
    /* The foot, and the pole with a lit edge. */
    pen_disc(pen, cx, floor - 2, 11, 2, BLACK_HI, BLACK_LO);
    pen_box(pen, cx - 10, floor - 2, 21, 3, BLACK_LO);
    pen_box(pen, cx - 4, floor - 5, 9, 3, BLACK);
    pen_box(pen, cx - 1, 22, 3, floor - 24, BLACK);
    pen_col(pen, cx + 1, 22, floor - 5, BLACK_HI);
    pen_col(pen, cx - 1, 22, floor - 5, BLACK_LO);
    /* A collar where the arms branch. */
    pen_box(pen, cx - 3, 30, 7, 3, BLACK_LO);
    pen_box(pen, cx - 3, 30, 7, 1, BLACK_HI);
    /* The arms and their heads, left, right, left: each on its own collar's height. */
    pen_line(pen, cx, 31, cx - 9, 16, BLACK);
    pen_line(pen, cx + 1, 31, cx - 8, 16, BLACK_HI);
    head(pen, cx - 10, 17, cx - 15, 8);
    pen_box(pen, cx - 3, 62, 7, 3, BLACK_LO);
    pen_box(pen, cx - 3, 62, 7, 1, BLACK_HI);
    pen_line(pen, cx, 63, cx + 9, 55, BLACK);
    pen_line(pen, cx + 1, 63, cx + 10, 55, BLACK_HI);
    head(pen, cx + 10, 56, cx + 15, 47);
    pen_box(pen, cx - 3, 94, 7, 3, BLACK_LO);
    pen_box(pen, cx - 3, 94, 7, 1, BLACK_HI);
    pen_line(pen, cx, 95, cx - 9, 80, BLACK);
    pen_line(pen, cx + 1, 95, cx - 8, 80, BLACK_HI);
    head(pen, cx - 10, 81, cx - 15, 72);
}
