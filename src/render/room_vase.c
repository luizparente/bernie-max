/*
 * room_vase.c - The glass vase of red flowers on the table: a bunch of big red blooms with gold
 *   hearts, dark green leaves and stems showing through the glass.
 */
#include "render/room_painters.h"

#include "render/room_colors.h"

#define GLASS_HI 0xdbeaf7u
#define GLASS    0x9fb9d4u
#define GLASS_LO 0x6f8bb0u

/* A bloom: five petals round a gold heart. */
static void bloom(const RoomPen *pen, int cx, int cy, int r)
{
    pen_disc(pen, cx, cy, r, r - 1, RED_HI, RED);
    pen_disc(pen, cx - r + 2, cy, 2, r - 2, RED, RED_LO);
    pen_disc(pen, cx + r - 2, cy - 1, 2, r - 2, RED_HI, RED);
    pen_disc(pen, cx, cy, 1, 1, GOLD_HI, GOLD);
    pen_dot(pen, cx - 2, cy + 1, RED_LO);
    pen_dot(pen, cx + 2, cy - 2, RED_HI);
}

void room_vase_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int cx = pen->w / 2;
    /* Leaves behind the flowers. */
    for (int i = 0; i < 6; i++) {
        const int dir = i % 2 == 0 ? -1 : 1;
        pen_stroke(pen, cx, 26, cx + dir * (9 + i * 2), 12 + i % 3 * 3, 3, i % 3 == 0 ? PINE_LO : PINE);
        pen_dot(pen, cx + dir * (9 + i * 2), 11 + i % 3 * 3, PINE_HI);
    }
    /* The stems, through the glass. */
    pen_line(pen, cx - 1, 25, cx - 8, 13, PINE_LO);
    pen_line(pen, cx, 25, cx + 8, 11, PINE_LO);
    pen_line(pen, cx, 25, cx, 12, PINE);
    /* The vase: a body that narrows to the neck, glass with water in it and a thick base. */
    for (int y = 24; y < pen->h; y++) {
        const int half = y < 30 ? 5 + (y - 24) / 2 : (y < 40 ? 8 : 8 - (y - 40) / 2);
        pen_run(pen, cx - half, cx + half, y, y > 31 ? GLASS_LO : GLASS);
        pen_dot(pen, cx + half, y, GLASS_HI);
        pen_dot(pen, cx + half - 1, y, GLASS_HI);
        pen_dot(pen, cx - half, y, GLASS_LO);
    }
    pen_run(pen, cx - 5, cx + 5, 24, GLASS_HI);                              /* the lip */
    pen_run(pen, cx - 6, cx + 6, pen->h - 1, GLASS_HI);                      /* the base's thick glass */
    pen_run(pen, cx - 5, cx + 5, pen->h - 2, GLASS);
    pen_line(pen, cx - 1, 25, cx - 7, 13, PINE_LO);                          /* stems again, in front of the water */
    pen_stroke(pen, cx, 32, cx, 38, 2, PINE);
    pen_stroke(pen, cx - 4, 33, cx - 3, 39, 2, PINE_LO);
    pen_stroke(pen, cx + 3, 33, cx + 4, 39, 2, PINE_LO);
    /* The blooms, the big ones lowest. */
    bloom(pen, cx - 12, 14, 6);
    bloom(pen, cx + 12, 11, 6);
    bloom(pen, cx, 8, 6);
    bloom(pen, cx - 5, 19, 5);
    bloom(pen, cx + 6, 20, 5);
}
