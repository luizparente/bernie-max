/*
 * room_shadow.c - The dark a piece of furniture throws on the floor strip under it: the floor's
 *   own pixels darkened in bands, dithered where they meet, strongest at the wall and fading out
 *   towards the edges. (It is painted over the floor and rugs, and under the furniture.)
 */
#include "render/room_painters.h"

#include "render/paint.h"
#include "render/room_colors.h"

#define SHADOW_BAND 40          /* how much of the dark each band adds, of 256 */

void room_shadow_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    for (int y = 0; y < pen->h; y++) {
        for (int x = 0; x < pen->w; x++) {
            const int edge = x < pen->w - x ? x : pen->w - 1 - x;                 /* how far in from the ends */
            const float along = (float)(edge < 10 ? edge : 10) / 10.0f;           /* 0 .. 1: fades at the ends */
            const float down = 1.0f - (float)y / (float)pen->h;                   /* strongest at the wall */
            const int level = dither_level(along * down * 4.0f, pen->wx + x, pen->wy + y);
            if (level > 0) {
                pen_dot(pen, x, y, rgb_mix(pen_peek(pen, x, y), FLOOR_DK, level * SHADOW_BAND));
            }
        }
    }
}
