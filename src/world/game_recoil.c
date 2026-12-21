/*
 * game_recoil.c - Bernie bounces off a creature he has struck (see game_recoil.h).
 */
#include "world/game_recoil.h"

#include "player/player_recoil.h"

void game_recoil_from_blow(Game *game)
{
    player_recoil_from_blow(&game->player);
}
