/*
 * game_bell_chamber.[ch] - Has he come to the Bell Chamber of the Clocktower (his middle past its first column)? The music races there (music_clocktower.h).
 */
#ifndef BERNIE_GAME_BELL_CHAMBER_H
#define BERNIE_GAME_BELL_CHAMBER_H

#include <stdbool.h>

#include "world/game.h"

bool game_in_bell_chamber(const Game *game);

#endif /* BERNIE_GAME_BELL_CHAMBER_H */
