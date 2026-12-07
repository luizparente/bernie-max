/*
 * voice_cane_throw.[ch] - SOUND_CANE_THROW: a whoosh with a spinning whistle,
 *   for a cane let fly.
 */
#ifndef BERNIE_VOICE_CANE_THROW_H
#define BERNIE_VOICE_CANE_THROW_H

#include "sound/chip.h"

/*
 * Cane throw: air rushing past a spinning stick. Band-passed noise (the gap
 * between a fast and a slow low-pass) swells and fades under a sine envelope,
 * a thin whistle rises and falls past you like a Doppler pass, shaken by the
 * cane's spin, and a tiny candy "tick" marks the moment it leaves the hand.
 */
float voice_cane_throw(Chip *chip, float t);

#endif /* BERNIE_VOICE_CANE_THROW_H */
