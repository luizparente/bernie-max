/*
 * game_pass.[ch] - Blizzard Pass as a whole: the wind, the Winter Staff's ring, the snowballs, the icicles, the three skeleton kinds, the snowbank tunnels and the
 * frozen travelers (nothing elsewhere). Two entry points, as the workshop has: the tick, and the shove that touching a hazard gives him.
 */
#ifndef BERNIE_GAME_PASS_H
#define BERNIE_GAME_PASS_H

#include "world/game.h"

/* Before he moves: the wind's push on him and Claire. */
void game_update_pass_wind(Game *game);

/* After he has moved: everything else. */
void game_update_pass(Game *game);

void game_shove_player_from_pass(Game *game);

#endif /* BERNIE_GAME_PASS_H */
