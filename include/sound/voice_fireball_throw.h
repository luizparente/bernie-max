/*
 * voice_fireball_throw.[ch] - SOUND_FIREBALL_THROW: a hot whoosh with a rising crackle, as the lantern lets a fireball go.
 */
#ifndef BERNIE_VOICE_FIREBALL_THROW_H
#define BERNIE_VOICE_FIREBALL_THROW_H

#include "sound/chip.h"

/* A burst of noise through a rising band (the whoosh of the flame) under a pulse that zips up an octave and a half, with a few crackle ticks. */
float voice_fireball_throw(Chip *chip, float t);

#endif /* BERNIE_VOICE_FIREBALL_THROW_H */
