/*
 * voice_lantern_pickup.[ch] - SOUND_LANTERN_PICKUP: the Fire Lantern taken: a warm ignition and a rising, shimmering chord.
 */
#ifndef BERNIE_VOICE_LANTERN_PICKUP_H
#define BERNIE_VOICE_LANTERN_PICKUP_H

#include "sound/chip.h"

/* A soft "whump" of flame catching (noise and a low sine), then three notes of a rising fire-chord (a minor triad
 * with a shimmering detuned partner), so it is unmistakably not the candy-cane chime. */
float voice_lantern_pickup(Chip *chip, float t);

#endif /* BERNIE_VOICE_LANTERN_PICKUP_H */
