/*
 * room_playroom_plush.c - The pile of plush at the left end of the cubby unit: a brown teddy bear, a panda, and a small beige
 *   bear with a red bow in front of them. (The lower 16 pixels of the piece are what he stands on; the heads rise above.)
 */
#include "render/room_colors.h"
#include "render/room_playroom_painters.h"

/* A bear's head: round ears, a face with a muzzle, a nose and two eyes. */
static void head(const RoomPen *pen, int cx, int cy, int r, uint32_t hi, uint32_t mid, uint32_t ear)
{
    pen_disc(pen, cx - r, cy - r, 1, 1, ear, ear);
    pen_disc(pen, cx + r, cy - r, 1, 1, ear, ear);
    pen_disc(pen, cx, cy, r, r, hi, mid);
    pen_box(pen, cx - 1, cy + 1, 3, 2, BEAR_HI);
    pen_dot(pen, cx, cy + 1, BLACK_DK);
    pen_dot(pen, cx - 2, cy - 1, BLACK_DK);
    pen_dot(pen, cx + 2, cy - 1, BLACK_DK);
}

void room_playroom_plush_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    /* The teddy: a brown body and head, a paler tummy. */
    pen_disc(pen, 9, 20, 7, 6, TEDDY_HI, TEDDY);
    pen_disc(pen, 9, 22, 3, 3, BEAR, BEAR_LO);
    head(pen, 9, 10, 5, TEDDY_HI, TEDDY, TEDDY_LO);

    /* The panda: white, with black ears, arms, legs and eye patches. */
    pen_disc(pen, 23, 20, 7, 6, WHITE_HI, WHITE);
    pen_disc(pen, 16, 21, 2, 3, BLACK, BLACK_DK);                         /* the arms, either side of the body */
    pen_disc(pen, 30, 21, 2, 3, BLACK, BLACK_DK);
    pen_disc(pen, 19, 25, 2, 1, BLACK, BLACK_DK);                         /* the legs */
    pen_disc(pen, 27, 25, 2, 1, BLACK, BLACK_DK);
    head(pen, 23, 10, 5, WHITE_HI, WHITE, BLACK_DK);
    pen_box(pen, 19, 8, 3, 3, BLACK_DK);                                  /* the eye patches, over the eyes */
    pen_box(pen, 25, 8, 3, 3, BLACK_DK);
    pen_dot(pen, 21, 9, WHITE_HI);
    pen_dot(pen, 25, 9, WHITE_HI);
    pen_box(pen, 22, 12, 3, 2, BLACK_LO);                                 /* the muzzle is dark on a panda */

    /* The beige bear in front, small, in its red bow. */
    pen_disc(pen, 16, 22, 4, 3, BEAR_HI, BEAR);
    head(pen, 16, 16, 3, BEAR_HI, BEAR, BEAR_LO);
    pen_run(pen, 14, 18, 19, RED_HI);
    pen_dot(pen, 16, 20, RED);
}
