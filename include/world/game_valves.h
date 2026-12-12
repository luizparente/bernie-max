/*
 * game_valves.[ch] - The valve wheels and levers and the world: only the Yo-Yo turns one, and a turned valve shuts every steam vent of its group for
 * VALVE_SHUT_TIME.
 */
#ifndef BERNIE_GAME_VALVES_H
#define BERNIE_GAME_VALVES_H

#include "world/game.h"

void game_update_valves(Game *game);

#endif /* BERNIE_GAME_VALVES_H */
