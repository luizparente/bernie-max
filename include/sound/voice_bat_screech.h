/*
 * voice_bat_screech.[ch] - SOUND_BAT_SCREECH: a shrill falling shriek as a bat dives.
 */
#ifndef BERNIE_VOICE_BAT_SCREECH_H
#define BERNIE_VOICE_BAT_SCREECH_H

#include "sound/chip.h"

/* A saw sweeping down from 4 kHz to 1.4 kHz with a fast vibrato, bright and short. */
float voice_bat_screech(Chip *chip, float t);

#endif /* BERNIE_VOICE_BAT_SCREECH_H */
