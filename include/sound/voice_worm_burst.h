/*
 * voice_worm_burst.[ch] - SOUND_WORM_BURST: dirt crunching apart as a worm bursts from the floor.
 */
#ifndef BERNIE_VOICE_WORM_BURST_H
#define BERNIE_VOICE_WORM_BURST_H

#include "sound/chip.h"

/* A crumbly burst of noise through a falling band, with a low rumble and a wet hiss behind it. */
float voice_worm_burst(Chip *chip, float t);

#endif /* BERNIE_VOICE_WORM_BURST_H */
