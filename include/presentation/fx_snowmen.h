/*
 * fx_snowmen.[ch] - Snowmen: their scarves in the wind, and the puffs of their
 *   snowballs.
 */
#ifndef BERNIE_FX_SNOWMEN_H
#define BERNIE_FX_SNOWMEN_H

#include "presentation/fx.h"

/* Blows every snowman's scarf on one tick. */
void update_snowman_scarves(Fx *fx, const Game *game);

/*
 * What a snowman's moments look like: red sparks and a puff as it wakes, dust
 * as it lands, flying chips of snow where its hand digs, glints when the ball is
 * packed, a burst of snow as it lets go, wisps of red smoke as its eyes die. An
 * angry one snorts steam and sheds the odd ember.
 */
void fx_observe_snowmen(Fx *fx, const Game *game);

#endif /* BERNIE_FX_SNOWMEN_H */
