/*
 * sfx_stables.[ch] - Reindeer Stables' creatures: the scarecrow's rustle, fork raise, lunge and its burst of straw; the crow's caw, wingbeat, the horseshoe's drop and clang and its squawk; the brute's step, the chain's
 *   whirl, the hook's swing, its grunt when a blow staggers it and its bellow when the last one throws it.
 */
#ifndef BERNIE_SFX_STABLES_H
#define BERNIE_SFX_STABLES_H

#include "sound/sfx.h"

/* One field of crows heard (the stables', or the ending's). */
void sfx_crow_field(Sfx *sfx, const Game *game, const CrowField *field);

void sfx_observe_stables(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_STABLES_H */
