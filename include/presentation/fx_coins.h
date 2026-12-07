/*
 * fx_coins.[ch] - Coins: the glitter of a new one, the flight to the counter,
 *   the counter's swell.
 */
#ifndef BERNIE_FX_COINS_H
#define BERNIE_FX_COINS_H

#include "presentation/fx.h"

void fx_observe_coins(Fx *fx, const Game *game);

/* The counter lags the coins: each lands, and only then is it counted. */
void fx_update_money(Fx *fx, const Game *game);

#endif /* BERNIE_FX_COINS_H */
