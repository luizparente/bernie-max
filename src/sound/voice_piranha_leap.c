/*
 * voice_piranha_leap.[ch] - SOUND_PIRANHA_LEAP: the piranha bursts out of the water: a spray of water and a bright upward chirp
 */
#include "sound/voice_piranha_leap.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_piranha_leap(Chip *chip, float t)
{
    const float spray = noise(chip, 0, 3400.0f) * 0.3f * expf(-t * 13.0f) * fade_in(t, 0.004f);
    const float chirp = sinf(TAU * (500.0f + 1500.0f * t) * t) * 0.18f * fade_out(t, 0.3f);
    return spray + chirp;
}
