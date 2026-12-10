/*
 * voice_plane_climb.[ch] - SOUND_PLANE_CLIMB: the engine opening up as the nose lifts.
 */
#ifndef BERNIE_VOICE_PLANE_CLIMB_H
#define BERNIE_VOICE_PLANE_CLIMB_H

#include "sound/chip.h"

/*
 * The nose coming up, 0.5 s: the engine note sweeping up half an octave with a rising rush of air, a short rounded swell that ends before the
 * next change of direction.
 */
float voice_plane_climb(Chip *chip, float t);

#endif /* BERNIE_VOICE_PLANE_CLIMB_H */
