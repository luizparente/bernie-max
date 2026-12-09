/*
 * voice_bat_wake.[ch] - SOUND_BAT_WAKE: an eerie rising squeal as a bat's eyes ignite.
 */
#ifndef BERNIE_VOICE_BAT_WAKE_H
#define BERNIE_VOICE_BAT_WAKE_H

#include "sound/chip.h"

/* Two detuned sines gliding up through a slow warble, with a breathy rasp under them. */
float voice_bat_wake(Chip *chip, float t);

#endif /* BERNIE_VOICE_BAT_WAKE_H */
