/*
 * sfx_countdown.[ch] - The bleep for each number of the respawn countdown.
 */
#ifndef BERNIE_SFX_COUNTDOWN_H
#define BERNIE_SFX_COUNTDOWN_H

#include "sound/sfx.h"

/*
 * The countdown after a fall bleeps as each number appears (the 5 at once). It
 * is the screen's, not a place in the world's: always in the middle, full volume.
 */
void sfx_observe_countdown(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_COUNTDOWN_H */
