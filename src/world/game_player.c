/*
 * game_player.[ch] - Where Bernie is, for the rules in game_*.c that need it.
 */
#include "world/game_player.h"

float game_player_center_x(const Game *game)
{
    return game->player.body.pos.x + game->player.body.size.x / 2.0f;
}
