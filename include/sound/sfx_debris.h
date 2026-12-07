/*
 * sfx_debris.[ch] - Presents and canes breaking.
 */
#ifndef BERNIE_SFX_DEBRIS_H
#define BERNIE_SFX_DEBRIS_H

#include "sound/sfx.h"

/*
 * Every shattered block or cane makes exactly one piece at grid cell (0, 0)
 * (see debris.h), so that piece, caught in the tick it appears, says what and
 * where it broke.
 */
void sfx_observe_debris(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_DEBRIS_H */
