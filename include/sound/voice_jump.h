/*
 * voice_jump.[ch] - SOUND_JUMP: a bright rising chirp, after Super Mario Bros.
 */
#ifndef BERNIE_VOICE_JUMP_H
#define BERNIE_VOICE_JUMP_H

#include "sound/chip.h"

/*
 * Jump: one pulse wave sliding up a little over an octave and a half in steps,
 * with a fatter one an octave under it, then holding and dying away.
 */
float voice_jump(Chip *chip, float t);

#endif /* BERNIE_VOICE_JUMP_H */
