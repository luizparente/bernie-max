/*
 * voice_plane_dive.[ch] - SOUND_PLANE_DIVE: the nose dropping into a dive.
 */
#ifndef BERNIE_VOICE_PLANE_DIVE_H
#define BERNIE_VOICE_PLANE_DIVE_H

#include "sound/chip.h"

/*
 * The nose going down, 0.55 s: a falling whistle (a thin sine sliding down an octave and a half) over a rush of air that swells as the plane
 * picks up speed, and the engine note easing off beneath.
 */
float voice_plane_dive(Chip *chip, float t);

#endif /* BERNIE_VOICE_PLANE_DIVE_H */
