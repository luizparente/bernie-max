/*
 * unlocks.h - What there is only for a player who has beaten the game: the wardrobe's costumes (player/outfit.h).
 *
 * The game is beaten when its last stage has been cleared, all the way through THE END. Nothing more is saved for it: the save
 * file already names the stages that are cleared, so a game beaten before there was anything to unlock counts too. The stage is
 * known by its key, not by being the last on the list, so that stages added later take nothing away. No SDL.
 */
#ifndef BERNIE_UNLOCKS_H
#define BERNIE_UNLOCKS_H

#include <stdbool.h>

#include "world/progress.h"
#include "world/stage.h"

bool game_beaten(const StageList *stages, const Progress *progress);

#endif /* BERNIE_UNLOCKS_H */
