/*
 * game_portcullises.[ch] - The Snow Fort's portcullises and the world (see game_portcullises.h).
 */
#include "world/game_portcullises.h"

#include "world/game_thing_blows.h"

static int strike_levers(void *game, Rect box, int dir)
{
    (void)dir;
    Game *g = game;
    return portcullises_strike(&g->fort.gates, &g->map, box);
}

void game_update_portcullises(Game *game)
{
    portcullises_update(&game->fort.gates, &game->map, body_rect(&game->player.body));
    game_strike_things(game, strike_levers, game);
}
