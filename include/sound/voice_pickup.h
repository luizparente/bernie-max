/*
 * voice_pickup.[ch] - SOUND_PICKUP: a bright three-note "got it" chime, for
 *   any item taken.
 */
#ifndef BERNIE_VOICE_PICKUP_H
#define BERNIE_VOICE_PICKUP_H

#include "sound/chip.h"

/*
 * Pick up: the "item get" of an 80's game. Three notes climbing a major chord,
 * two quick and the last held with a slight shake, in a hollow square wave
 * with a triangle-ish octave over the top for sparkle.
 */
float voice_pickup(Chip *chip, float t);

#endif /* BERNIE_VOICE_PICKUP_H */
