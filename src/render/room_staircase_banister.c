/*
 * room_staircase_banister.c - The signature of the hall: the oak banister. A turned newel post at the foot of the stairs
 *   and another at the head of the flight, a rounded handrail climbing between them parallel to the nosings, and under
 *   the rail the turned balusters, two to a tread, each standing on its carpet. Variant 1 carries the rail on along
 *   the gallery, a baluster every half a step, to the edge of the box and so off the scene (no post at that end).
 *
 * Everything is placed from the numbers of world/room_staircase.h (where the first step is, how high the landing
 * is), in the room's coordinates, and drawn into the piece's own box: the box is only the room for it.
 */
#include "render/room_staircase_painters.h"

#include "render/room_staircase_colors.h"
#include "world/room_staircase.h"

#define RAIL_W 5                /* the handrail's depth, in pixels */
#define NEWEL_W 9               /* the posts: wider at the foot and the cap than in the shaft */

static int local_x(const RoomPen *pen, int x)
{
    return x - pen->wx;
}

static int local_y(const RoomPen *pen, int y)
{
    return y - pen->wy;
}

/* One row of a turned part, `w` wide round the column cx: shaded on the left, lit on the right. */
static void turned_row(const RoomPen *pen, int cx, int y, int w)
{
    const int left = cx - w / 2;
    pen_run(pen, left, left + w - 1, y, OAK);
    pen_dot(pen, left, y, w > 2 ? OAK_DK : OAK_LO);
    if (w > 3) {
        pen_dot(pen, left + 1, y, OAK_LO);
    }
    pen_dot(pen, left + w - 1, y, OAK_HI);
}

/*
 * A turned baluster from `top` for `length` rows: a square under the rail, a bead, a long slim shaft, a vase and a
 * square foot. The widths from the top, and from the foot upwards.
 */
static void baluster(const RoomPen *pen, int cx, int top, int length)
{
    static const int k_top[] = { 3, 3, 3, 2, 2, 3, 4, 4, 3, 2, 2 };
    static const int k_foot[] = { 3, 3, 3, 2, 3, 4, 5, 5, 4, 3, 2 };
    const int heads = (int)(sizeof k_top / sizeof k_top[0]);
    const int feet = (int)(sizeof k_foot / sizeof k_foot[0]);
    for (int row = 0; row < length; row++) {
        int w = 2;                                          /* the shaft */
        if (row < heads) {
            w = k_top[row];
        } else if (length - 1 - row < feet) {
            w = k_foot[length - 1 - row];
        }
        turned_row(pen, cx, top + row, w);
    }
}

/* A newel post from `top` down to `bottom` (its last row): a ball on a neck, a cap block, a shaft with a bead, a foot block. */
static void newel(const RoomPen *pen, int cx, int top, int bottom)
{
    pen_disc(pen, cx, top + 4, 4, 4, OAK_HI, OAK_LO);
    pen_dot(pen, cx + 1, top + 2, DOOR_HI);
    for (int y = top + 9; y <= bottom; y++) {
        int w = 7;
        if (y < top + 11) {
            w = 4;                                          /* the neck under the ball */
        } else if (y < top + 14) {
            w = NEWEL_W;                                    /* the cap */
        } else if (y > bottom - 8) {
            w = NEWEL_W;                                    /* the foot */
        } else if (y == (top + bottom) / 2 || y == (top + bottom) / 2 + 1) {
            w = NEWEL_W - 1;                                /* a bead round the shaft's middle */
        }
        turned_row(pen, cx, y, w);
    }
    pen_run(pen, cx - NEWEL_W / 2, cx + NEWEL_W / 2, bottom, OAK_DK);
    pen_run(pen, cx - NEWEL_W / 2, cx + NEWEL_W / 2, top + 14, OAK_DK);
    pen_run(pen, cx - NEWEL_W / 2, cx + NEWEL_W / 2, bottom - 7, OAK_HI);
}

/* The handrail: a line of the room's coordinates, RAIL_W deep, lit on top and shaded under. */
static void rail(const RoomPen *pen, int x0, int y0, int x1, int y1)
{
    static const uint32_t k_tone[RAIL_W] = { OAK_HI, OAK_HI, OAK, OAK_LO, OAK_DK };
    for (int i = 0; i < RAIL_W; i++) {
        pen_line(pen, local_x(pen, x0), local_y(pen, y0) + i - RAIL_W / 2, local_x(pen, x1), local_y(pen, y1) + i - RAIL_W / 2,
                 k_tone[i]);
    }
}

static void flight(const RoomPen *pen)
{
    const int foot_x = STAIRCASE_FOOT_X;
    const int head_x = STAIRCASE_TOP_X;
    const int rail_y0 = STAIRCASE_FLOOR_Y - STAIRCASE_STEP - STAIRCASE_RAIL_H;       /* over the first nosing */
    const int rail_y1 = STAIRCASE_TOP_Y - STAIRCASE_RAIL_H;                          /* over the last */
    rail(pen, foot_x, rail_y0, head_x, rail_y1);
    for (int step = 0; step < STAIRCASE_STEPS - 1; step++) {
        const int tread = STAIRCASE_FLOOR_Y - (step + 1) * STAIRCASE_STEP;           /* the carpet's top */
        for (int d = 3; d <= 11; d += 8) {                                           /* two to a tread, 8 apart */
            const int x = foot_x + step * STAIRCASE_STEP + d;
            const bool by_a_post = (step == 0 && d == 3) || (step == STAIRCASE_STEPS - 2 && d == 11);
            if (!by_a_post) {
                const int top = rail_y0 - (x - foot_x) + RAIL_W / 2 + 1;
                baluster(pen, local_x(pen, x), local_y(pen, top), tread - top);
            }
        }
    }
    newel(pen, local_x(pen, foot_x), local_y(pen, STAIRCASE_FLOOR_Y - 68), local_y(pen, STAIRCASE_FLOOR_Y - 1));
    newel(pen, local_x(pen, head_x), local_y(pen, rail_y1 - 8), local_y(pen, STAIRCASE_TOP_Y - 1));
}

static void gallery(const RoomPen *pen)
{
    const int rail_y = STAIRCASE_TOP_Y - STAIRCASE_RAIL_H;
    const int end_x = pen->wx + pen->w - 1;                         /* the rail runs on to the box's edge, which is the room's: off the scene */
    rail(pen, pen->wx, rail_y, end_x, rail_y);
    for (int x = STAIRCASE_TOP_X + 11; x <= end_x; x += 8) {
        const int top = rail_y + RAIL_W / 2 + 1;
        baluster(pen, local_x(pen, x), local_y(pen, top), STAIRCASE_TOP_Y - top);
    }
}

void room_staircase_banister_paint(const RoomPen *pen, int variant)
{
    if (variant == 0) {
        flight(pen);
    } else {
        gallery(pen);
    }
}
