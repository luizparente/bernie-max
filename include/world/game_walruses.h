/*
 * game_walruses.[ch] - The Walrus Bruisers and the world: they plod, rear and slam (walrus.h); a slam shoves him if he is on the ice near it and cracks every thin plate within WALRUS_SLAM_REACH_PX; the first blow staggers one, the second flings it; one that plods into him shoves him.
 */
#ifndef BERNIE_GAME_WALRUSES_H
#define BERNIE_GAME_WALRUSES_H

#include "world/game.h"

void game_update_walruses(Game *game);
void game_shove_player_from_walruses(Game *game);

#endif /* BERNIE_GAME_WALRUSES_H */
