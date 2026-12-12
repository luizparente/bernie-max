/*
 * game_foundry.[ch] - Where the village turns into the Baron's foundry: from VILLAGE_FOUNDRY_MUSIC_LEAD_COLS before the gate on, the music goes dark
 * (music_tracks.h) and the sky is smoky.
 */
#ifndef BERNIE_GAME_FOUNDRY_H
#define BERNIE_GAME_FOUNDRY_H

#include <stdbool.h>

#include "world/game.h"

/* Is this a village and has he come to the foundry's stretch (his middle past the point where the music goes dark)? */
bool game_in_foundry(const Game *game);

#endif /* BERNIE_GAME_FOUNDRY_H */
