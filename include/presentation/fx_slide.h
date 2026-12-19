/*
 * fx_slide.[ch] - Glacier Slide's effects, all read from the tick's `SlideEvent`s and the sledge's state (never fed back): snow spray off the runners in
 * three strengths by speed (a trickle, a fan, a roaring rooster tail with flecks), blue sparkles on the ice and fat white puffs in the powder, a glittering
 * trail in the air, the burst of a clean landing (the brief's reward: snow flung out both sides and gold sparks), a thud for a rough one, chips and
 * snow at a blow, coins that fly to the counter, the cloud of the wall's crash into the last ramp and the dust the avalanche throws ahead of it.
 */
#ifndef BERNIE_FX_SLIDE_H
#define BERNIE_FX_SLIDE_H

#include "presentation/fx.h"

void fx_observe_slide(Fx *fx, const Game *game);

#endif /* BERNIE_FX_SLIDE_H */
