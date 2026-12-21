/*
 * voice_walrus_step.[ch] - SOUND_WALRUS_STEP: the Walrus Bruiser shuffles forward: a heavy thump and the flap of a flipper
 */
#include "sound/voice_walrus_step.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_walrus_step(Chip *chip, float t)
{
    const float thump = sinf(TAU * 72.0f * t) * 0.4f * expf(-t * 22.0f);
    const float flap = noise(chip, 0, 900.0f) * 0.2f * expf(-(t - 0.02f) * 26.0f) * (t > 0.02f ? 1.0f : 0.0f);
    return thump + flap;
}
