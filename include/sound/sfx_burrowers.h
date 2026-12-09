/*
 * sfx_burrowers.[ch] - The worms in the floor: bursting out, and recoiling from a blow.
 */
#ifndef BERNIE_SFX_BURROWERS_H
#define BERNIE_SFX_BURROWERS_H

#include "sound/sfx.h"

/* A worm bursting out of the ground (npc/burrower.h events) is heard where it comes out; one struck gives the worm's cry. */
void sfx_observe_burrowers(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_BURROWERS_H */
