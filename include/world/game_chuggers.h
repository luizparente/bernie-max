/*
 * game_chuggers.[ch] - The Choo-Choo Chuggers and the world: a blow on the roof or the smokestack (fist, boomerang, fireball, Yo-Yo, a somersault landing
 * on it, which bounces him) counts, anywhere else it clanks; a charging one, or the spikes of a still one, shoves him like a penguin does.
 */
#ifndef BERNIE_GAME_CHUGGERS_H
#define BERNIE_GAME_CHUGGERS_H

#include "world/game.h"

void game_update_chuggers(Game *game);
void game_shove_player_from_chuggers(Game *game);

#endif /* BERNIE_GAME_CHUGGERS_H */
