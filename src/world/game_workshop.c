/*
 * game_workshop.[ch] - The Elf Workshop as a whole (see game_workshop.h).
 */
#include "world/game_workshop.h"

#include "world/game_attic.h"
#include "world/game_belts.h"
#include "world/game_cogs.h"

#include "world/game_chuggers.h"
#include "world/game_jumpers.h"
#include "world/game_machines.h"
#include "world/game_rollers.h"
#include "world/game_tinsel.h"
#include "world/game_trundlers.h"
#include "world/game_valves.h"
#include "world/game_warps.h"
#include "world/game_yoyo.h"

static bool in_workshop(const Game *game)
{
    return game->params.theme == LEVEL_THEME_WORKSHOP;
}

void game_update_workshop(Game *game)
{
    if (!in_workshop(game)) {
        return;
    }
    game_update_belts(game);
    game_update_machines(game);
    game_update_valves(game);
    game_update_rollers(game);
    game_update_trundlers(game);
    game_update_jumpers(game);
    game_update_chuggers(game);
    game_update_cogs(game);
    game_update_tinsel(game);
    game_update_warps(game);
    game_update_attic(game);
}

void game_shove_player_from_workshop(Game *game)
{
    if (!in_workshop(game)) {
        return;
    }
    game_shove_player_from_machines(game);
    game_shove_player_from_rollers(game);
    game_shove_player_from_trundlers(game);
    game_shove_player_from_jumpers(game);
    game_shove_player_from_chuggers(game);
    game_shove_player_from_cogs(game);
}
