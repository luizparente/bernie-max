/*
 * game_stables_music.[ch] - Which of Reindeer Stables' two tracks plays: the jig while he is in the yard and the hall, the driving beat once he has reached the hayloft (kept apart so the sound tool links it alone).
 */
#ifndef BERNIE_GAME_STABLES_MUSIC_H
#define BERNIE_GAME_STABLES_MUSIC_H

#include <stdbool.h>

#include "world/game.h"

/* True in the stables once Bernie has reached the hayloft's first column or gone past it. False elsewhere (and for NULL). */
bool game_in_stables_loft(const Game *game);

#endif /* BERNIE_GAME_STABLES_MUSIC_H */
