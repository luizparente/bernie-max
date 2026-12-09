/*
 * voice_bat_hit.[ch] - SOUND_BAT_HIT: a small sharp "eek" as a bat is knocked out of the screen.
 */
#ifndef BERNIE_VOICE_BAT_HIT_H
#define BERNIE_VOICE_BAT_HIT_H

#include "sound/chip.h"

/* A bright pulse falling fast in pitch with a snappy click at the start. */
float voice_bat_hit(Chip *chip, float t);

#endif /* BERNIE_VOICE_BAT_HIT_H */
