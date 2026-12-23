/*
 * voice_toad_land.[ch] - SOUND_TOAD_LAND: it drops into another pool: a fat plunge and rings lapping.
 */
#include "sound/voice_toad_land.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_toad_land(Chip *chip, float t)
{
    const float plunge = sinf(TAU * (70.0f + 180.0f * expf(-14.0f * t)) * t) * 0.6f * expf(-t / 0.1f);
    const float spray = noise(chip, 0, 1500.0f) * 0.3f * expf(-t / 0.06f);
    const float lap = sinf(TAU * (330.0f + 60.0f * sinf(TAU * 8.0f * t)) * t) * 0.18f * fade_in(t, 0.12f) * fade_out(t, 0.36f);
    return (plunge + spray + lap) * fade_in(t, 0.003f) * fade_out(t, 0.36f);
}
