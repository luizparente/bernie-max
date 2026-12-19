/*
 * voice_barrel_bounce.[ch] - SOUND_BARREL_BOUNCE: a cask hops a step as it rolls: a hollow wooden knock
 */
#include "sound/voice_barrel_bounce.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_barrel_bounce(Chip *chip, float t)
{
    const float knock = sinf(TAU * (180.0f - 300.0f * minf(t, 0.05f)) * t) * expf(-t / 0.05f);
    return knock + noise(chip, 0, 3000.0f) * 0.25f * expf(-t / 0.02f);
}
