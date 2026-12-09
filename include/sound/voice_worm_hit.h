/*
 * voice_worm_hit.[ch] - SOUND_WORM_HIT: a wet "splut" as a worm is struck.
 */
#ifndef BERNIE_VOICE_WORM_HIT_H
#define BERNIE_VOICE_WORM_HIT_H

#include "sound/chip.h"

/* A low sine thumped down in pitch and a burst of soft noise, like something squashy knocked flat. */
float voice_worm_hit(Chip *chip, float t);

#endif /* BERNIE_VOICE_WORM_HIT_H */
