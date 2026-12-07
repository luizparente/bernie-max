/*
 * sfx_pickups.[ch] - The one pickup chime that serves every item.
 */
#ifndef BERNIE_SFX_PICKUPS_H
#define BERNIE_SFX_PICKUPS_H

#include "sound/sfx.h"

/*
 * Anything Bernie takes gets the same chime. A new kind of item adds its own
 * "was there, now taken" check here, next to the canes'.
 *
 * A planted cane that leaves the field was taken (a shattered cane is the
 * thrown or wielded one, never a planted one), but only while the same level
 * is being played: a new level has different canes in the same slots.
 */
void sfx_observe_pickups(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_PICKUPS_H */
