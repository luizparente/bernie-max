/*
 * room_ceiling_light.c - A recessed light in the ceiling and the warm pool of light it throws on
 *   the wall: the game's one glow (soft_glow.h).
 */
#include "render/room_painters.h"

#include "render/room_colors.h"

#define POOL_HALF_W 56.0f       /* the pool's reach sideways... */
#define POOL_REACH 112.0f       /* ...and down the wall */
#define POOL_PEAK 170.0f

void room_ceiling_light_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int cx = pen->w / 2;
    pen_pool(pen, cx, 8, POOL_HALF_W, POOL_REACH, 11, LIGHT_WARM, POOL_PEAK);
    /* The fixture: a dark ring, and the lamp in it. */
    pen_disc(pen, cx, 8, 9, 2, CEIL_HI, CEIL_DK);
    pen_disc(pen, cx, 8, 6, 1, LIGHT_HOT, LIGHT_WARM);
    pen_run(pen, cx - 4, cx + 4, 8, LIGHT_HOT);
}
