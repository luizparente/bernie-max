/*
 * voice_blow.c - SOUND_BLOW: a blow lands (see voice_blow.h).
 */
#include "sound/voice_blow.h"

#include <math.h>

#include "core/mathutil.h"

float voice_blow(Chip *chip, float t)
{
    const float crack = noise(chip, 0, 5200.0f - 3600.0f * minf(t / 0.05f, 1.0f)) * expf(-t / 0.014f);
    const float tok = sine(chip, 0, 330.0f * expf(-14.0f * t) + 95.0f) * expf(-t / 0.045f);
    const float thump = sine(chip, 1, 48.0f + 60.0f * expf(-40.0f * t)) * expf(-t / 0.05f);
    return 0.55f * crack + 0.55f * tok + 0.85f * thump;
}
