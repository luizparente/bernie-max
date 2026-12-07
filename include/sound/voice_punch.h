/*
 * voice_punch.[ch] - SOUND_PUNCH: a snappy noise "pow" over a falling blip,
 *   after Alex Kidd.
 */
#ifndef BERNIE_VOICE_PUNCH_H
#define BERNIE_VOICE_PUNCH_H

#include "sound/chip.h"

/*
 * Punch: a crack of noise that dulls quickly, a blip dropping from a squeak to
 * a low note, and a thump of low sine for the weight behind the fist.
 */
float voice_punch(Chip *chip, float t);

#endif /* BERNIE_VOICE_PUNCH_H */
