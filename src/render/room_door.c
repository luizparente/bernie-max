/*
 * room_door.c - The barn doors at the right of the room: planks of barn wood with a Z of braces, a
 *   black pull, and the black rail along the top they slide on, hung from two wheels. There are two
 *   leaves, side by side, and they are ONE wardrobe, one piece: the left leaf is the right one as in a
 *   mirror (its pull, its brace and its shading all swapped), so the pair is symmetrical and the pulls
 *   meet in the middle. Each leaf starts at its inner end (no gap, no frame of its own there): the two meet
 *   at a single seam, one dark column (the right leaf paints it), under one rail that is unbroken
 *   across the middle and has its end caps at the outer ends only, where it overhangs the leaves.
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

#define RAIL_H 8
#define DOOR_X 0                /* the leaf starts at the rail's inner end (the seam); the outer end overhangs */
#define OVERHANG 10             /* how far the rail runs past the leaf at its outer end */
#define DOOR_Y 10
#define PLANK 17                /* six boards to a leaf: 6 x 17 = 102 of the 112 it is designed at */

static void door(const RoomPen *pen, bool seam)
{
    const int w = pen->w;
    const int dw = w - OVERHANG;
    const uint32_t inner = seam ? BARN_DK : BARN_HI;     /* the inner edge: the seam, or the lit edge that meets it */
    const int dh = pen->h - DOOR_Y;

    /* The planks: vertical boards 17 wide, each its own shade, with the grain and a seam between. */
    for (int i = 0; i < dw / PLANK; i++) {
        const int x = DOOR_X + i * PLANK;
        const int tweak = (int)(hash2(i, 0, 0xd00u) % 3u);
        pen_box(pen, x, DOOR_Y, PLANK, dh, tweak == 0 ? BARN_HI : (tweak == 1 ? BARN : BARN_LO));
        pen_col(pen, x + PLANK - 1, DOOR_Y, DOOR_Y + dh - 1, BARN_HI);
        pen_col(pen, x, DOOR_Y, DOOR_Y + dh - 1, i == 0 ? inner : BARN_DK);
        pen_speckle(pen, x + 1, DOOR_Y, PLANK - 2, dh, BARN_LO, 26, 0xd01u + (uint32_t)i);
        pen_speckle(pen, x + 1, DOOR_Y, PLANK - 2, dh, BARN_HI, 14, 0xd02u + (uint32_t)i);
        for (int g = 0; g < 3; g++) {                                         /* a knot or a long grain line */
            const int gy = DOOR_Y + 10 + (int)(hash2(i, g, 0xd03u) % (uint32_t)(dh - 24));
            pen_run(pen, x + 3, x + 3 + (int)(hash2(i, g, 0xd04u) % 8u), gy, BARN_DK);
        }
    }
    /* The frame: a top and a foot board and a Z brace in between. */
    pen_box(pen, DOOR_X, DOOR_Y, dw, 9, BARN_LO);
    pen_run(pen, DOOR_X, DOOR_X + dw - 1, DOOR_Y, BARN_HI);
    pen_run(pen, DOOR_X, DOOR_X + dw - 1, DOOR_Y + 8, BARN_DK);
    pen_box(pen, DOOR_X, DOOR_Y + dh - 9, dw, 9, BARN_LO);
    pen_run(pen, DOOR_X, DOOR_X + dw - 1, DOOR_Y + dh - 9, BARN_HI);
    pen_stroke(pen, DOOR_X + 6, DOOR_Y + dh - 14, DOOR_X + dw - 7, DOOR_Y + 14, 6, BARN_LO);
    pen_stroke(pen, DOOR_X + 7, DOOR_Y + dh - 15, DOOR_X + dw - 6, DOOR_Y + 13, 1, BARN_HI);
    pen_col(pen, DOOR_X + dw - 1, DOOR_Y, DOOR_Y + dh - 1, BARN_HI);
    pen_col(pen, DOOR_X, DOOR_Y, DOOR_Y + dh - 1, inner);
    /* The black pull, and the guide at the foot. */
    pen_box(pen, DOOR_X + 12, DOOR_Y + 50, 4, 24, BLACK);
    pen_col(pen, DOOR_X + 15, DOOR_Y + 50, DOOR_Y + 73, BLACK_HI);
    pen_box(pen, DOOR_X + 10, DOOR_Y + 48, 8, 3, BLACK_LO);
    pen_box(pen, DOOR_X + 10, DOOR_Y + 73, 8, 3, BLACK_LO);
    pen_box(pen, DOOR_X + dw / 2 - 3, pen->h - 3, 6, 3, BLACK);
    /* The shadow the door throws on the wall beside it (at its outer end: the inner ends meet). */
    for (int y = DOOR_Y; y < pen->h; y++) {
        pen_dot(pen, DOOR_X + dw, y, bayer4(pen->wx + 1, pen->wy + y) < 9 ? WALL_DK : WALL_LO);
    }
    /* The rail, with two wheels carrying the door. */
    pen_box(pen, 0, 0, w, RAIL_H, BLACK);
    pen_run(pen, 0, w - 1, 0, BLACK_HI);
    pen_run(pen, 0, w - 1, 1, BLACK_HI);
    pen_run(pen, 0, w - 1, RAIL_H - 1, BLACK_DK);
    pen_run(pen, 0, w - 1, RAIL_H - 2, BLACK_LO);
    for (int i = 0; i < 2; i++) {
        const int x = DOOR_X + 8 + i * (dw - 24);
        pen_disc(pen, x + 4, 5, 4, 4, BLACK_HI, BLACK_LO);
        pen_disc(pen, x + 4, 5, 1, 1, BLACK_DK, BLACK_DK);
        pen_box(pen, x + 2, RAIL_H, 5, 4, BLACK_LO);
    }
    pen_box(pen, w - 3, 0, 3, RAIL_H, BLACK_HI);                            /* the rail's end cap, at the outer end only */
}

/* The pair, as one piece (so that the outline runs round the whole wardrobe and never between the leaves):
 * the left half is the right one in a mirror. */
void room_door_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    RoomPen left = *pen;
    left.w = pen->w / 2;
    left.rw = pen->rw / 2;
    left.flip = true;
    door(&left, false);
    RoomPen right = left;
    right.ox = pen->ox + left.rw;
    right.wx = pen->wx + left.rw;
    right.flip = false;
    door(&right, true);
}
