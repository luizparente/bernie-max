/*
 * game_valves.[ch] - The valve wheels and levers and the world (see game_valves.h).
 */
#include "world/game_valves.h"

#include "world/game_item_blow.h"

void game_update_valves(Game *game)
{
    ValveField *valves = &game->workshop.valves;
    valves_update(valves);
    Rect blow;
    int blow_dir;
    if (game_item_blow(game, &blow, &blow_dir)) {
        if (valves_strike(valves, blow) > 0) {
            game_item_landed(game);
        }
    }
    for (int i = 0; i < MAX_VALVES; i++) {
        if (valves->items[i].events & VALVE_EVENT_TURN) {
            (void)steams_shut(&game->workshop.steams, valves->items[i].group);
        }
    }
}
