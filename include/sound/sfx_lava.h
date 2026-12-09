/*
 * sfx_lava.[ch] - The lava of the cave: the plunge, and a bubble now and then.
 */
#ifndef BERNIE_SFX_LAVA_H
#define BERNIE_SFX_LAVA_H

#include "sound/sfx.h"

/* Bernie going into the lava (game->lava_falls went up) is a plunge where he went in; and, now and then, a bubble bursts in a lake that is on screen. */
void sfx_observe_lava(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_LAVA_H */
