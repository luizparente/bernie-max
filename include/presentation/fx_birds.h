/*
 * fx_birds.[ch] - The evil birds' effects: a spray of its own plumage when it sees the plane and a burst of feathers when it meets it. (The plumage a
 * feather takes is the nearest of the particle tints to the bird's own colours.)
 */
#ifndef BERNIE_FX_BIRDS_H
#define BERNIE_FX_BIRDS_H

#include "presentation/fx.h"

void fx_observe_birds(Fx *fx, const Game *game);

#endif /* BERNIE_FX_BIRDS_H */
