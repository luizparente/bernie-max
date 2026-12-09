/*
 * fx_fireball.[ch] - The Fire Lantern's effects: the trail of flame, the embers it sheds, the flash where it is cast
 *   and where it meets something.
 */
#ifndef BERNIE_FX_FIREBALL_H
#define BERNIE_FX_FIREBALL_H

#include "presentation/fx.h"

/* Where the fireball was `age` ticks ago (0: now), for the streak drawn behind it. False past the end of the trail. */
bool fx_fireball_trail(const Fx *fx, int age, Vec2 *at);

void fx_observe_fireball(Fx *fx, const Game *game);

#endif /* BERNIE_FX_FIREBALL_H */
