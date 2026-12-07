/*
 * sfx_penguins.[ch] - A penguin struck, and struck again.
 */
#ifndef BERNIE_SFX_PENGUINS_H
#define BERNIE_SFX_PENGUINS_H

#include "sound/sfx.h"

int8_t sfx_penguin_state_of(const Penguin *penguin);

/*
 * A penguin that goes up into the air was struck just now. Where it came from
 * says which blow: from walking, the first (it tumbles and returns); from
 * dazed, the finishing one (it is banished). One that was not there a tick ago
 * is a new level, not a hit.
 */
void sfx_observe_penguins(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_PENGUINS_H */
