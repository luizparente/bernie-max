/*
 * game_foundry.[ch] - Where the village turns into the Baron's foundry (see game_foundry.h).
 */
#include "world/game_foundry.h"

#include "core/config.h"
#include "core/tuning.h"
#include "world/game_player.h"

bool game_in_foundry(const Game *game)
{
    return game->params.theme == LEVEL_THEME_VILLAGE &&
           game_player_center_x(game) >= (float)((game->village.gate_first - VILLAGE_FOUNDRY_MUSIC_LEAD_COLS) * TILE_SIZE);
}
