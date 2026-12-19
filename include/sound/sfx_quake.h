/*
 * sfx_quake.[ch] - What is heard when the mine shakes (see quake.h): a long deep rumble at the first tremor and again every QUAKE_RUMBLE_GAP while it lasts, and a thud under his feet at each heave
 * of the ground. Listens only (sfx.h). Both sounds are the earthquake's own, heard the same wherever he stands (the whole mine shakes).
 */
#ifndef BERNIE_SFX_QUAKE_H
#define BERNIE_SFX_QUAKE_H

#include "sound/sfx.h"

void sfx_observe_quake(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_QUAKE_H */
