/*
 * room_bedroom_light.c - The big round LED light, flush with the ceiling: seen from the side it is a flat white
 *   disc with a lit top and a pale underside, and the soft pool of light it throws on the wall under it (the
 *   game's one glow, soft_glow.h).
 */
#include "render/room_bedroom_painters.h"


#include "render/room_bedroom_colors.h"

#define DISC_HALF_W 28          /* the disc's half width */
#define DISC_TOP 9              /* where it begins: inside the ceiling, so that it is flush */
#define DISC_H 7
#define POOL_HALF_W 70.0f       /* the pool's reach sideways... */
#define POOL_REACH 108.0f       /* ...and down the wall */
#define POOL_PEAK 160.0f
#define LIGHT_COLD 0xfff6e6

void room_bedroom_light_paint(const RoomPen *pen, int variant)
{
    (void)variant;
    const int cx = pen->w / 2;
    pen_pool(pen, cx, DISC_TOP, POOL_HALF_W, POOL_REACH, DISC_TOP + DISC_H, LIGHT_COLD, POOL_PEAK);
    /* The disc: a flat white lozenge, lit on top, a pale underside, a shadowed rim. */
    pen_round(pen, cx - DISC_HALF_W, DISC_TOP, 2 * DISC_HALF_W, DISC_H, WF_HI);
    pen_run(pen, cx - DISC_HALF_W + 2, cx + DISC_HALF_W - 3, DISC_TOP + DISC_H - 2, WF);
    pen_run(pen, cx - DISC_HALF_W + 3, cx + DISC_HALF_W - 4, DISC_TOP + DISC_H - 1, WF_LO);
    pen_dot(pen, cx - DISC_HALF_W, DISC_TOP + 2, WF_LO);
    pen_col(pen, cx - DISC_HALF_W, DISC_TOP + 1, DISC_TOP + DISC_H - 2, WF_LO);
    pen_run(pen, cx - DISC_HALF_W + 4, cx + DISC_HALF_W - 5, DISC_TOP + DISC_H, CE_HI);       /* its glow on the ceiling */
}
