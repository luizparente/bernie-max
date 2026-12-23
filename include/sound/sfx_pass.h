/*
 * sfx_pass.[ch] - What is heard on Blizzard Pass: the wind that never stops (a loop, rising as a gust comes and the howl that warns of it), the giant snowballs (rumble, roll in, burst,
 * thrown by a sled, landing), crumbling ledges, the three skeletons' every verb, the arrows that stick, the Winter Staff, the frozen travelers and the
 * snowbank tunnels. Listens only (sfx.h); the pass's skeleton freezes sound in sfx_ice.c with every other creature's.
 */
#ifndef BERNIE_SFX_PASS_H
#define BERNIE_SFX_PASS_H

#include "sound/sfx.h"

/* Gain of the wind loop at rest and at the peak of a gust (it is a background; the gust howl is the warning). */
#define SFX_PASS_WIND_GAIN_REST 0.30f
#define SFX_PASS_WIND_GAIN_GUST 0.60f

/* One field of skeletons heard (the pass's, or the ending's). */
void sfx_wanderer_field(Sfx *sfx, const Game *game, const WandererField *field);

void sfx_observe_pass(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_PASS_H */
