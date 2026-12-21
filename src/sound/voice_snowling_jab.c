/*
 * voice_snowling_jab.[ch] - SOUND_SNOWLING_JAB: a snowling thrusts its spoon: a quick whoosh and a dry wooden knock
 */
#include "sound/voice_snowling_jab.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snowling_jab(Chip *chip, float t)
{
    const float whoosh = noise(chip, 0, 3200.0f - 2000.0f * t / 0.16f) * 0.4f * fade_in(t, 0.01f) * expf(-t / 0.07f);
    const float knock = t > 0.05f ? sinf(TAU * 230.0f * t) * 0.5f * expf(-(t - 0.05f) / 0.04f) : 0.0f;
    return whoosh + knock;
}
