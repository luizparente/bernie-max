/*
 * game_halls_things.[ch] - The halls' small things: crystal spikes and icicle chandeliers that prick him, silver crystal coins he picks up, and ice sculptures that any blow shatters for the coins inside.
 */
#ifndef BERNIE_GAME_HALLS_THINGS_H
#define BERNIE_GAME_HALLS_THINGS_H

#include "world/game.h"

void game_update_halls_things(Game *game);
void game_shove_player_from_halls_things(Game *game);

/* The box of a hazard or a coin or a sculpture (an empty one for any other kind). */
Rect game_halls_thing_rect(const HallsProp *prop);

/* A blow (or a thrown cane) on every sculpture `box` touches; how many broke. */
int game_halls_shatter(Game *game, Rect box);

#endif /* BERNIE_GAME_HALLS_THINGS_H */
