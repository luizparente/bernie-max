/*
 * game_halls_chandeliers.[ch] - The halls' chandeliers, platforms and lifts at work: what rides a mover goes with it, and the low chandeliers swing across the way.
 */
#ifndef BERNIE_GAME_HALLS_CHANDELIERS_H
#define BERNIE_GAME_HALLS_CHANDELIERS_H

#include "world/game.h"

void game_update_halls_chandeliers(Game *game);

/* The box of a low chandelier that shoves him: its lower tier of glass. */
Rect game_halls_sweep_rect(const HallsProp *prop);
void game_shove_player_from_halls_chandeliers(Game *game);

#endif /* BERNIE_GAME_HALLS_CHANDELIERS_H */
