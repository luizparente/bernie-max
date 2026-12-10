/*
 * voice_plane_wind.[ch] - SOUND_PLANE_WIND: the rush of air past the open cockpit and the wings, a loop.
 */
#ifndef BERNIE_VOICE_PLANE_WIND_H
#define BERNIE_VOICE_PLANE_WIND_H

#include "sound/chip.h"

/*
 * The wind of flight, a loop 0.8 s long: a band of airy tones (a comb of partials from 300 Hz to 2.4 kHz, each a multiple of 1.25 Hz and each
 * swelling and fading at its own whole number of cycles per loop, which sounds like a rushing noise and still joins without a click) and a low
 * flutter of cloth. It is louder the faster the plane goes and when it dives.
 */
float voice_plane_wind(Chip *chip, float t);

#endif /* BERNIE_VOICE_PLANE_WIND_H */
