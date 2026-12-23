/*
 * game_clock_works.[ch] - The tower's works and the world: the machines run (and the platforms carry him), any blow works a lever, a key or a brass panel, and what has teeth shoves him.
 */
#ifndef BERNIE_GAME_CLOCK_WORKS_H
#define BERNIE_GAME_CLOCK_WORKS_H

#include "world/game.h"

/* Before he moves this tick: every machine's clock runs and its footholds are where he can land on them. */
void game_update_clock_machines(Game *game);

/* After he has: blows on levers, keys and panels, and the panels' slide. */
void game_update_clock_works(Game *game);

void game_shove_player_from_clock_works(Game *game);

#endif /* BERNIE_GAME_CLOCK_WORKS_H */
