/*
 * fx_coins.[ch] - Coins: the glitter of a new one, the flight to the counter,
 *   the counter's swell.
 */
#ifndef BERNIE_FX_COINS_H
#define BERNIE_FX_COINS_H

#include "presentation/fx.h"

void fx_observe_coins(Fx *fx, const Game *game);

/* Sets one coin flying to the counter from screen pixel `from` (the `stagger`th taken this tick starts a little later); false when every flyer is busy (the counter then catches up by itself). */
bool fx_launch_flyer(Fx *fx, Vec2 from, int stagger);

/* The counter lags the coins: each lands, and only then is it counted. */
void fx_update_money(Fx *fx, const Game *game);

#endif /* BERNIE_FX_COINS_H */
