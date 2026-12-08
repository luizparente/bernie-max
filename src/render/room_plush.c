/*
 * room_plush.c - The doll sitting on the sofa: brown hair in two bunches with red ribbons, a round
 *   face, a pale dress and two small feet sticking out in front.
 */
#include "render/room_painters.h"

#include "render/room_colors.h"

#define HAIR_HI 0x9a6a45u
#define HAIR    0x6e4529u
#define HAIR_LO 0x472a1au
#define SKIN_HI 0xf7cfa8u
#define SKIN    0xe3a97fu

void room_plush_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int cx = pen->w / 2;
    /* The dress, and the feet. */
    pen_round(pen, cx - 5, 11, 10, 8, WHITE);
    pen_col(pen, cx + 4, 12, 17, WHITE_HI);
    pen_col(pen, cx - 5, 12, 17, WHITE_LO);
    pen_run(pen, cx - 4, cx + 3, 18, WHITE_LO);
    pen_run(pen, cx - 4, cx + 3, 14, RED);                               /* a red sash */
    pen_box(pen, cx - 5, pen->h - 2, 4, 2, RED_LO);
    pen_box(pen, cx + 1, pen->h - 2, 4, 2, RED_LO);
    /* The head: skin, hair over it, a fringe. */
    pen_disc(pen, cx, 6, 5, 5, SKIN_HI, SKIN);
    pen_box(pen, cx - 5, 1, 11, 3, HAIR);
    pen_box(pen, cx - 4, 0, 9, 1, HAIR_HI);
    pen_col(pen, cx - 5, 2, 6, HAIR_LO);
    pen_box(pen, cx - 3, 4, 3, 1, HAIR);
    pen_box(pen, cx + 1, 4, 3, 1, HAIR);
    pen_dot(pen, cx - 2, 6, BLACK_LO);                                   /* eyes */
    pen_dot(pen, cx + 2, 6, BLACK_LO);
    pen_dot(pen, cx - 3, 8, RED_HI);                                     /* cheeks */
    pen_dot(pen, cx + 3, 8, RED_HI);
    /* Two bunches with their ribbons. */
    pen_box(pen, 0, 3, 2, 5, HAIR);
    pen_box(pen, pen->w - 2, 3, 2, 5, HAIR_HI);
    pen_dot(pen, 0, 2, RED_HI);
    pen_dot(pen, pen->w - 1, 2, RED_HI);
}
