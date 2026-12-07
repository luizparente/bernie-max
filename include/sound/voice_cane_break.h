/*
 * voice_cane_break.[ch] - SOUND_CANE_BREAK: a brittle snap and a spray of
 *   glassy tinkles.
 */
#ifndef BERNIE_VOICE_CANE_BREAK_H
#define BERNIE_VOICE_CANE_BREAK_H

#include "sound/chip.h"

/*
 * Candy cane break: a dry snap with a quick falling crack, then eight glassy
 * tinkles spilling one after another, each a sine with an inharmonic overtone.
 */
float voice_cane_break(Chip *chip, float t);

#endif /* BERNIE_VOICE_CANE_BREAK_H */
