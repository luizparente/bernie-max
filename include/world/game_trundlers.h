/*
 * game_trundlers.[ch] - The Tin Soldier Trundlers and the world: they march (carried by the belts), a somersault stomp tips one onto its back
 * and gives him a small bounce, every other blow (fist, boomerang, fireball, Yo-Yo, the somersault's body) flings it, and walking into one shoves him like a penguin does.
 */
#ifndef BERNIE_GAME_TRUNDLERS_H
#define BERNIE_GAME_TRUNDLERS_H

#include "world/game.h"

void game_update_trundlers(Game *game);
void game_shove_player_from_trundlers(Game *game);

#endif /* BERNIE_GAME_TRUNDLERS_H */
