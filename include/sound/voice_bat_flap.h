/*
 * voice_bat_flap.[ch] - SOUND_BAT_FLAP: a soft leathery flutter of wings.
 */
#ifndef BERNIE_VOICE_BAT_FLAP_H
#define BERNIE_VOICE_BAT_FLAP_H

#include "sound/chip.h"

/* A short puff of low-passed noise with a dull thump under it: quiet, as it is heard over and over. */
float voice_bat_flap(Chip *chip, float t);

#endif /* BERNIE_VOICE_BAT_FLAP_H */
