/*
 * room_staircase_beam.c - The boxed-in beam over the stairs: a white box hung from the ceiling, its lower lip catching
 *   the light, its end faces shaded, and a dithered shadow cast on the wall under it.
 */
#include "render/room_staircase_painters.h"

#include "render/paint.h"
#include "render/room_staircase_colors.h"

#define LIP_H 3                 /* the rounded lower edge */
#define SHADOW_H 4              /* the shadow on the wall under it */

void room_staircase_beam_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int face = pen->h - LIP_H - SHADOW_H;
    pen_ramp(pen, 0, 0, pen->w, face, DOOR, DOOR_LO, 3);
    pen_speckle(pen, 0, 0, pen->w, face, DOOR_HI, 8, 0xbe41u);
    pen_box(pen, 0, face, pen->w, 1, DOOR_HI);                  /* the lip: lit, then turning away into shade */
    pen_box(pen, 0, face + 1, pen->w, 1, DOOR_LO);
    pen_box(pen, 0, face + 2, pen->w, 1, DOOR_DK);
    pen_box(pen, 0, 0, 3, face + LIP_H, DOOR_LO);               /* the ends */
    pen_col(pen, 3, 0, face + 1, DOOR_DK);
    pen_box(pen, pen->w - 3, 0, 3, face + LIP_H, DOOR_HI);
    for (int y = 0; y < SHADOW_H; y++) {
        for (int x = 0; x < pen->w; x++) {
            if (bayer4(pen->wx + x, pen->wy + face + LIP_H + y) < SHADOW_H * 2 - y * 2 - 1) {
                pen_dot(pen, x, face + LIP_H + y, HALL_WALL_DK);
            }
        }
    }
}
