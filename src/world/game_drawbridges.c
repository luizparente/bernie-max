/*
 * game_drawbridges.[ch] - The Snow Fort's drawbridges and the world (see game_drawbridges.h).
 */
#include "world/game_drawbridges.h"

#include "world/game_thing_blows.h"

static int strike_levers(void *field, Rect box, int dir)
{
    (void)dir;
    return drawbridges_strike(field, box);
}

void game_update_drawbridges(Game *game)
{
    DrawbridgeField *field = &game->fort.bridges;
    drawbridges_update(field, &game->map);
    game_strike_things(game, strike_levers, field);
}
