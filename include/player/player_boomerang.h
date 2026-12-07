/*
 * player_boomerang.[ch] - The golden boomerang in his hands: the throw, the
 *   catch and their poses.
 */
#ifndef BERNIE_PLAYER_BOOMERANG_H
#define BERNIE_PLAYER_BOOMERANG_H

#include "player/player.h"

void player_boom_try_start(Player *player, const Input *input);

/* Advances a running throw by one tick (before the facing is chosen). */
void player_boom_advance(Player *player);

/* The same throw in mid-air: no crouch to coil into, and the legs of a jump. */
PlayerPose player_boom_air_pose(const Player *player);

PlayerPose player_boom_pose(const Player *player);

#endif /* BERNIE_PLAYER_BOOMERANG_H */
