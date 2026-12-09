/*
 * game_fireball.[ch] - The Fire Lantern's fireball and the world: where it is, and what it knocks out.
 */
#ifndef BERNIE_GAME_FIREBALL_H
#define BERNIE_GAME_FIREBALL_H

#include "world/game.h"

/* Advances the fireball one tick over the stretch of the world on screen (it burns presents open, ends on rock). */
void game_update_fireball(Game *game);

/* Each penguin (worm) it meets is thrown out of the screen the way it flies; it flies on through them. */
void game_strike_penguins_with_fireball(Game *game);

#endif /* BERNIE_GAME_FIREBALL_H */
