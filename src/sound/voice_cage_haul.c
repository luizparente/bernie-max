/*
 * voice_cage_haul.[ch] - SOUND_CAGE_HAUL: the lift cage hauls him up into the light: a rattle of chain that rises and a bright bell at the top.
 */
#include "sound/voice_cage_haul.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cage_haul(Chip *chip, float t)
{
    const float rattle = noise(chip, 0, 2500.0f + 1500.0f * t) * (0.4f + 0.4f * sinf(TAU * (14.0f + 10.0f * t) * t)) * sinf((TAU / 2.0f) * t / 1.0f) * 0.45f;
    const float u = t - 0.7f;
    return rattle + (u > 0.0f ? sinf(TAU * 1568.0f * u) * expf(-u / 0.2f) * 0.35f : 0.0f);
}
