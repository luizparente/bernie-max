/*
 * voice_macaque_land.[ch] - SOUND_MACAQUE_LAND: it lands: a soft double thump and the flap of its towel.
 */
#include "sound/voice_macaque_land.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_macaque_land(Chip *chip, float t)
{
    const float thump = sinf(TAU * (120.0f - 250.0f * t) * t) * 0.6f * expf(-t / 0.04f);
    const float second = t > 0.045f ? sinf(TAU * 95.0f * (t - 0.045f)) * 0.4f * expf(-(t - 0.045f) / 0.03f) : 0.0f;
    const float flap = noise(chip, 0, 3600.0f) * 0.2f * fade_in(t, 0.03f) * expf(-t / 0.06f);
    return (thump + second + flap) * fade_in(t, 0.002f) * fade_out(t, 0.16f);
}
