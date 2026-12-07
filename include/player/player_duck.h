/*
 * player_duck.[ch] - Ducking: the crouch, its speed and standing up only when
 *   there is headroom.
 */
#ifndef BERNIE_PLAYER_DUCK_H
#define BERNIE_PLAYER_DUCK_H

#include "player/player.h"

/*
 * Ducking starts on the ground with DOWN held and ends when DOWN is released
 * or Bernie leaves the ground, but only if there is room to stand up.
 */
void player_update_ducking(Player *player, const Input *input,
                           const TileMap *map);

#endif /* BERNIE_PLAYER_DUCK_H */
