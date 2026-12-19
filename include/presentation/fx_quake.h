/*
 * fx_quake.[ch] - The mine shaking (see quake.h): dust and grit rain from the roof across the whole screen while it rages, thicker the stronger it is, and a burst of it at every heave of the
 * ground, with a puff kicked up round his boots. Read-only (fx.h); the picture itself is thrown by render/draw_quake.
 */
#ifndef BERNIE_FX_QUAKE_H
#define BERNIE_FX_QUAKE_H

#include "presentation/fx.h"

void fx_observe_quake(Fx *fx, const Game *game);

#endif /* BERNIE_FX_QUAKE_H */
