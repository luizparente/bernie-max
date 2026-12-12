/*
 * game_boiler.[ch] - Whether the Elf Workshop's music has gone industrial: from WORKSHOP_BOILER_MUSIC_LEAD_COLS before the boiler hall to the end.
 */
#ifndef BERNIE_GAME_BOILER_H
#define BERNIE_GAME_BOILER_H

#include <stdbool.h>

#include "world/game.h"

bool game_in_boiler(const Game *game);

#endif /* BERNIE_GAME_BOILER_H */
