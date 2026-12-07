/*
 * player_snow.[ch] - The snow cycle: scooping, throwing a snowball or a cane,
 *   and the poses of both.
 */
#ifndef BERNIE_PLAYER_SNOW_H
#define BERNIE_PLAYER_SNOW_H

#include "player/player.h"

/* Advances a running cycle by one tick (runs before the facing is chosen, so
 * that a new cycle can start facing the other way). */
void player_snow_advance(Player *player, const Input *input, TileMap *map,
                         CaneField *canes, ProjectilePool *projectiles,
                         DebrisPool *debris);

/*
 * Shift starts a cycle: with a sword in hand (a fresh press), it throws that;
 * otherwise on a cane he is standing in front of, if there is one (and then no
 * snow is scooped), otherwise on snowy ground.
 */
void player_snow_try_start(Player *player, const Input *input,
                           const CaneField *canes,
                           const ProjectilePool *projectiles);

/* A cane thrown in mid-air: its wind-up, swing and follow-through, in the air. */
PlayerPose player_cane_air_pose(const Player *player);

PlayerPose player_snow_pose(const Player *player);

#endif /* BERNIE_PLAYER_SNOW_H */
