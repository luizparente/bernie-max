/*
 * voice_double_jump.[ch] - SOUND_DOUBLE_JUMP: the second jump, in the air.
 */
#ifndef BERNIE_VOICE_DOUBLE_JUMP_H
#define BERNIE_VOICE_DOUBLE_JUMP_H

#include "sound/chip.h"

/*
 * Double jump: the ground jump's chirp again but higher and quicker, a fifth above it on a thin pulse for a glassy ring, with a flutter on
 * the way up like the spin of the somersault it starts, so it never sounds like a repeated jump.
 */
float voice_double_jump(Chip *chip, float t);

#endif /* BERNIE_VOICE_DOUBLE_JUMP_H */
