/*
 * voice_plane_engine.[ch] - SOUND_PLANE_ENGINE: the radial engine of the red biplane, a loop.
 */
#ifndef BERNIE_VOICE_PLANE_ENGINE_H
#define BERNIE_VOICE_PLANE_ENGINE_H

#include "sound/chip.h"

/*
 * The biplane's engine, a loop 0.8 s long: a deep rattling drone, a 75 Hz base with its harmonics (every one a multiple of 1.25 Hz, so each
 * makes a whole number of cycles in the loop and the join cannot click) chopped 25 times a second by the cylinders firing, with a thin
 * buzz of the propeller on top. The pitch and loudness follow the throttle when it is played (sfx_plane.c).
 */
float voice_plane_engine(Chip *chip, float t);

#endif /* BERNIE_VOICE_PLANE_ENGINE_H */
