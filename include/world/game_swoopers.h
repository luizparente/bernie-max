/*
 * game_swoopers.[ch] - The Gravebat Swoopers and the world: they hang until he passes beneath, flash, swoop and climb back; every blow flings one away.
 */
#ifndef BERNIE_GAME_SWOOPERS_H
#define BERNIE_GAME_SWOOPERS_H

#include "world/game.h"

/* One tick of the swoopers, and what he strikes them with. */
void game_update_swoopers(Game *game);

/* A swooper in its dive that touches him shoves him like a penguin does. */
void game_shove_player_from_swoopers(Game *game);

#endif /* BERNIE_GAME_SWOOPERS_H */
