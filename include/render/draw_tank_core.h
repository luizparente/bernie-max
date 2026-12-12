/*
 * draw_tank_core.[ch] - The Cannon Tank's reactor, the sugar core on its back where a blow counts (TANK_CORE_* in tuning.h: the hit box is the same 22 x 14 px
 * whatever is painted). Shut, it is a copper boiler dome with a steel band, rivets and a valve wheel on a hazard-striped collar; open (the tank is
 * venting) the dome splits into two plates folded back and a molten sugar core boils in its cradle, flickering with sparks. The more the tank is hurt the more the
 * dome is scorched and cracked. Painted per pixel like the tank (see draw_tank_look.h).
 */
#ifndef BERNIE_DRAW_TANK_CORE_H
#define BERNIE_DRAW_TANK_CORE_H

#include "render/draw_tank_look.h"

/* The dome's middle and its collar's bottom: in the picture's x and up. */
#define CORE_MID_X   (-12)
#define CORE_BASE_UP 24

/* The colour of the reactor's pixel at (x right of the tank's middle, up from its feet); TANK_NONE where it is not. */
uint32_t tank_core_pixel(const TankLook *look, int x, int up);

#endif /* BERNIE_DRAW_TANK_CORE_H */
