/*
 * voice_lava_bubble.[ch] - SOUND_LAVA_BUBBLE: a soft low "blup" of a bubble bursting in the lava.
 */
#ifndef BERNIE_VOICE_LAVA_BUBBLE_H
#define BERNIE_VOICE_LAVA_BUBBLE_H

#include "sound/chip.h"

/* A short sine that pops upward in pitch and dies quickly: quiet, because it is heard now and then. */
float voice_lava_bubble(Chip *chip, float t);

#endif /* BERNIE_VOICE_LAVA_BUBBLE_H */
