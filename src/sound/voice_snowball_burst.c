/*
 * voice_snowball_burst.[ch] - SOUND_SNOWBALL_BURST: a giant snowball breaks against a rock: a thump and a long fall of snow
 */
#include "sound/voice_snowball_burst.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snowball_burst(Chip *chip, float t)
{
    const float thump = sinf(TAU * (90.0f - 40.0f * t) * t) * expf(-t / 0.09f) * 0.8f;
    const float fall = noise(chip, 0, 1800.0f) * 0.5f * expf(-t / 0.22f);
    return thump + fall;
}
