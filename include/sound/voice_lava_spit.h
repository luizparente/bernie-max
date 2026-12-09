/*
 * voice_lava_spit.[ch] - SOUND_LAVA_SPIT: a lake throws a blob of fire up.
 */
#ifndef BERNIE_VOICE_LAVA_SPIT_H
#define BERNIE_VOICE_LAVA_SPIT_H

#include "sound/chip.h"

/* A low thump that rises as it is thrown, with a hot band of noise opening upward and a short crackle on top. */
float voice_lava_spit(Chip *chip, float t);

#endif /* BERNIE_VOICE_LAVA_SPIT_H */
