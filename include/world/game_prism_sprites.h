/*
 * game_prism_sprites.[ch] - The Prism Sprites and the world: they hover and fire, every blow strikes them, and they (or their beam) shove him.
 */
#ifndef BERNIE_GAME_PRISM_SPRITES_H
#define BERNIE_GAME_PRISM_SPRITES_H

#include "world/game.h"

void game_update_prism_sprites(Game *game);
void game_shove_player_from_prism_sprites(Game *game);

#endif /* BERNIE_GAME_PRISM_SPRITES_H */
