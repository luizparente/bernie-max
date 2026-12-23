/*
 * player_glide.[ch] - Holding jump in the air with the Silver Crane Fan in his hand opens it over his head: he sinks slowly (FAN_GLIDE_FALL_SPEED). `Player.gliding` says it is open.
 */
#ifndef BERNIE_PLAYER_GLIDE_H
#define BERNIE_PLAYER_GLIDE_H

#include "core/input.h"
#include "player/player.h"

void player_glide(Player *player, const Input *input);

#endif /* BERNIE_PLAYER_GLIDE_H */
