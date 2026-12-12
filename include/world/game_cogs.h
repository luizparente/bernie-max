/*
 * game_cogs.[ch] - The Elf Workshop's wall gears and the world: the gears turn, and a tooth that touches him shoves him like a penguin does (no damage, the usual grace period).
 */
#ifndef BERNIE_GAME_COGS_H
#define BERNIE_GAME_COGS_H

#include "world/game.h"

void game_update_cogs(Game *game);
void game_shove_player_from_cogs(Game *game);

#endif /* BERNIE_GAME_COGS_H */
