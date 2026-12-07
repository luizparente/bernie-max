/*
 * voice_hurt.[ch] - SOUND_HURT: a crunch of impact and a wobbling, sagging
 *   "ow".
 */
#ifndef BERNIE_VOICE_HURT_H
#define BERNIE_VOICE_HURT_H

#include "sound/chip.h"

/*
 * Hurt: an ugly crunch of noise and a low thud at the moment of impact, then a
 * narrow pulse wave sagging from a yelp down to a groan while it wobbles, like
 * a cartoon "ow" that runs out of air.
 */
float voice_hurt(Chip *chip, float t);

#endif /* BERNIE_VOICE_HURT_H */
