/*
 * voice_lava_plunge.[ch] - SOUND_LAVA_PLUNGE: a heavy wet "gloop" and a long hiss, for Bernie falling into the lava.
 */
#ifndef BERNIE_VOICE_LAVA_PLUNGE_H
#define BERNIE_VOICE_LAVA_PLUNGE_H

#include "sound/chip.h"

/* A low sine that sags from a thump into a bubbling gurgle, over a long fading hiss of steam. */
float voice_lava_plunge(Chip *chip, float t);

#endif /* BERNIE_VOICE_LAVA_PLUNGE_H */
