/*
 * voice_plane_start.[ch] - SOUND_PLANE_START: the engine catching as the flight begins.
 */
#ifndef BERNIE_VOICE_PLANE_START_H
#define BERNIE_VOICE_PLANE_START_H

#include "sound/chip.h"

/*
 * The engine turning over and catching, 1.0 s: a few coughs that come quicker and quicker (a dropping, stuttering pulse), a spray of noise from the
 * exhaust, then the drone climbing to its idle and settling, so the loop that takes over (voice_plane_engine) starts where this ends.
 */
float voice_plane_start(Chip *chip, float t);

#endif /* BERNIE_VOICE_PLANE_START_H */
