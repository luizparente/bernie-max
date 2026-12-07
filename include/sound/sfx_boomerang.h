/*
 * sfx_boomerang.[ch] - Sounds of the golden boomerang: throw, catch, and the
 *   whirr that follows it (Doppler).
 */
#ifndef BERNIE_SFX_BOOMERANG_H
#define BERNIE_SFX_BOOMERANG_H

#include "sound/sfx.h"

/*
 * The golden boomerang: the throw sounds as the cycle starts (its charge is
 * the wind-up), the catch as it lands; in between its spin is a loop that
 * follows it: panned and attenuated like any sound at its place, dipping a
 * little when it is far off, and bent in pitch by whether it is coming or going.
 */
void sfx_observe_boomerang(Sfx *sfx, const Game *game);

#endif /* BERNIE_SFX_BOOMERANG_H */
