/*
 * voice_boulder_roll.[ch] - SOUND_BOULDER_ROLL: a boulder is let go and rolls: a rumble that wobbles with the turn.
 */
#include "sound/voice_boulder_roll.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_boulder_roll(Chip *chip, float t)
{
    const float env = sinf((TAU / 2.0f) * t / 0.9f);
    return noise(chip, 0, 700.0f) * (0.5f + 0.5f * sinf(TAU * 9.0f * t)) * env * 0.6f + sinf(TAU * 48.0f * t) * env * 0.3f;
}
