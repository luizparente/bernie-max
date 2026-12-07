/*
 * fx_penguins.[ch] - A penguin struck: sparkles in the air, a burst on the
 *   finishing blow.
 */
#ifndef BERNIE_FX_PENGUINS_H
#define BERNIE_FX_PENGUINS_H

#include "presentation/fx.h"

int8_t fx_penguin_state_of(const Penguin *penguin);

/*
 * A penguin that has just been struck bursts into sparkles, one in the air
 * throws off snow and glints as it goes, and one that lands puffs up dust.
 */
void fx_observe_penguins(Fx *fx, const Game *game);

#endif /* BERNIE_FX_PENGUINS_H */
