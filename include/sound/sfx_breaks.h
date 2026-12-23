/*
 * sfx_breaks.[ch] - The sound of a breakable wall giving way to a weapon in his hand (observes game->break_events).
 */
#ifndef BERNIE_SFX_BREAKS_H
#define BERNIE_SFX_BREAKS_H

#include "sound/sfx.h"

void sfx_observe_breaks(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_BREAKS_H */
