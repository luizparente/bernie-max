/*
 * game_valves.[ch] - The valve wheels and levers and the world (see game_valves.h).
 */
#include "world/game_valves.h"

#include "world/game_thing_blows.h"

static int strike_wheels(void *field, Rect box, int dir)
{
    (void)dir;
    return valves_strike(field, box);
}

void game_update_valves(Game *game)
{
    ValveField *valves = &game->workshop.valves;
    valves_update(valves);
    game_strike_things(game, strike_wheels, valves);
    for (int i = 0; i < MAX_VALVES; i++) {
        if (valves->items[i].events & VALVE_EVENT_TURN) {
            (void)steams_shut(&game->workshop.steams, valves->items[i].group);
        }
    }
}
