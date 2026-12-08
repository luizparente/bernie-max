/*
 * voice_room_shift.[ch] - SOUND_ROOM_SHIFT: the soft "whoosh-bip" of going from one room into the next.
 */
#ifndef BERNIE_VOICE_ROOM_SHIFT_H
#define BERNIE_VOICE_ROOM_SHIFT_H

#include "sound/chip.h"

/*
 * A short, mild sweep: a sine and a quiet square gliding up a fifth (E5 to B5) with a breath of noise at the
 * start, under a soft attack and a long fade, so that walking from room to room never startles. It plays at
 * the darkest moment of the fade (sfx_room_shift).
 */
float voice_room_shift(Chip *chip, float t);

#endif /* BERNIE_VOICE_ROOM_SHIFT_H */
