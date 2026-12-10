/*
 * game_thin_ice.[ch] - The lake's thin ice, as a rule of the game: what stands on a patch starts its clock (thin_ice.h),
 * and every tick the patches count down, crack and break.
 */
#ifndef BERNIE_GAME_THIN_ICE_H
#define BERNIE_GAME_THIN_ICE_H

#include "world/game.h"

/* One tick of the ice: Bernie on a patch starts it; every started patch ticks on, and at the end a hole opens under whatever stands on it. */
void game_update_thin_ice(Game *game);

#endif /* BERNIE_GAME_THIN_ICE_H */
