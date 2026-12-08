/*
 * room_kitchen_blender.c - The blender: a black base with its dial, a tall glass jar with a steel collar, a black lid.
 *   A one-tile block on the counter.
 */
#include "render/room_kitchen_painters.h"

#include "render/paint.h"
#include "render/room_kitchen_colors.h"

void room_kitchen_blender_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int w = pen->w;
    const int h = pen->h;
    pen_box(pen, 1, h - 5, w - 2, 5, BLACK_LO);                          /* the base */
    pen_run(pen, 2, w - 3, h - 5, BLACK_HI);
    pen_col(pen, w - 2, h - 4, h - 1, BLACK);
    pen_dot(pen, 4, h - 3, KSS_HI);                                      /* the dial */
    pen_dot(pen, 5, h - 3, KSS_LO);
    pen_box(pen, 3, 2, w - 6, h - 8, 0xd2e4ff);                          /* the jar, glass */
    pen_box(pen, 4, 7, w - 8, h - 13, 0xf2f6ff);                         /* with something pale in it */
    pen_col(pen, w - 5, 3, h - 8, 0xffffff);
    pen_col(pen, 3, 2, h - 7, 0x9db2e0);
    pen_run(pen, 3, w - 4, h - 7, KSS);                                  /* the collar */
    pen_box(pen, 2, 0, w - 4, 2, BLACK);                                 /* the lid */
    pen_run(pen, 3, w - 4, 0, BLACK_HI);
}
