/*
 * voice_fireball_hit.[ch] - SOUND_FIREBALL_HIT: a sizzling "fsshh-pop" where a fireball meets rock or knocks something out.
 */
#ifndef BERNIE_VOICE_FIREBALL_HIT_H
#define BERNIE_VOICE_FIREBALL_HIT_H

#include "sound/chip.h"

/* A short pop (a falling sine) and a hiss of noise that dies away, with a couple of sparks. */
float voice_fireball_hit(Chip *chip, float t);

#endif /* BERNIE_VOICE_FIREBALL_HIT_H */
