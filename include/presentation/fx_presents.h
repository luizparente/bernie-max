/*
 * fx_presents.[ch] - Floating presents: hover, glow, smoke, and dipping under
 *   weight.
 */
#ifndef BERNIE_FX_PRESENTS_H
#define BERNIE_FX_PRESENTS_H

#include "presentation/fx.h"

/*
 * Floating presents hover, give off a faint wisp of smoke in their colour
 * (from just above the box, rising), and sink a little under Bernie's weight
 * or a penguin's (heavier if taller), springing back when it steps off.
 */
void fx_observe_presents(Fx *fx, const Game *game);

#endif /* BERNIE_FX_PRESENTS_H */
