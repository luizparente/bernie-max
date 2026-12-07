/*
 * fx_boomerang.[ch] - The golden boomerang's glittering trail.
 */
#ifndef BERNIE_FX_BOOMERANG_H
#define BERNIE_FX_BOOMERANG_H

#include "presentation/fx.h"

/*
 * The golden boomerang. Taking it lets off a shower of gold. While he winds up
 * for the throw sparks gather at the cocked hand, more of them the closer he is
 * to letting go; the release is a burst of gold and a kick of snow dust at his
 * feet; in the air it leaves a streak (kept here, the renderer draws it) and
 * sheds glints; it flashes at the far end of its flight and where it strikes a
 * wall, and bursts into sparks as it lands in his hand.
 */
void fx_observe_boomerang(Fx *fx, const Game *game);

#endif /* BERNIE_FX_BOOMERANG_H */
