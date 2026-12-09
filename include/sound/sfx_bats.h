/*
 * sfx_bats.[ch] - The bats: waking, diving, beating their wings, knocked out.
 */
#ifndef BERNIE_SFX_BATS_H
#define BERNIE_SFX_BATS_H

#include "sound/sfx.h"

/* Each bat's one-tick events (npc/bat.h) are the cues; each is heard where the bat is. */
void sfx_observe_bats(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_BATS_H */
