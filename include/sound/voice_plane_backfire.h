/*
 * voice_plane_backfire.[ch] - SOUND_PLANE_BACKFIRE: the pop and crackle of the engine when the throttle is cut.
 */
#ifndef BERNIE_VOICE_PLANE_BACKFIRE_H
#define BERNIE_VOICE_PLANE_BACKFIRE_H

#include "sound/chip.h"

/*
 * The throttle snapped shut, 0.3 s: one hard pop (a burst of noise and a dropping thump) and two or three smaller crackles after it, as an old
 * radial coughs unburnt fuel.
 */
float voice_plane_backfire(Chip *chip, float t);

#endif /* BERNIE_VOICE_PLANE_BACKFIRE_H */
