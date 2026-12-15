/*
 * voice_snowball_land.[ch] - SOUND_SNOWBALL_LAND: a snowball comes down hard: a low thud in a puff of snow
 */
#include "sound/voice_snowball_land.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snowball_land(Chip *chip, float t)
{
    return sinf(TAU * 58.0f * t) * expf(-t / 0.08f) * 0.9f + noise(chip, 0, 1500.0f) * 0.3f * expf(-t / 0.1f);
}
