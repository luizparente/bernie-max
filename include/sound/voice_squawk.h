/*
 * voice_squawk.[ch] - The penguin's indignant "wak!", shared by its hit and
 *   its banish.
 */
#ifndef BERNIE_VOICE_SQUAWK_H
#define BERNIE_VOICE_SQUAWK_H

#include "sound/chip.h"

/*
 * A raspy squawk: two clipped sawtooth voices a fifth apart, bending up by
 * `rise` and sagging back, shaken by a fast vibrato. `st` is seconds since it
 * began (nothing before it); `pitch` is its base frequency in Hz.
 */
float squawk(Chip *chip, float st, float pitch, float rise, float length);

#endif /* BERNIE_VOICE_SQUAWK_H */
