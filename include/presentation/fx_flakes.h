/*
 * fx_flakes.[ch] - The falling snow: three depths, drifting with a lazy sway.
 */
#ifndef BERNIE_FX_FLAKES_H
#define BERNIE_FX_FLAKES_H

#include "presentation/fx.h"

#define FLAKES_PER_256_PX   96      /* density, per 256 px of screen width */

/* Far flakes are the most numerous, near ones the fewest. */
int fx_flake_layer_for(int index);

void update_flakes(Fx *fx);

#endif /* BERNIE_FX_FLAKES_H */
