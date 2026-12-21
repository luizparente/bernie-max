/*
 * voice_brute_step.[ch] - SOUND_BRUTE_STEP: the brute plods: a heavy boot on timber and the drag of a chain
 */
#include "sound/voice_brute_step.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_brute_step(Chip *chip, float t)
{
    const float thud = sinf(TAU * (70.0f - 20.0f * t) * t) * 0.65f * expf(-t / 0.07f);
    const float chain = t > 0.04f ? noise(chip, 0, 5200.0f) * 0.18f * (0.5f + 0.5f * sinf(TAU * 60.0f * t)) * fade_out(t - 0.04f, 0.16f) : 0.0f;
    return thud + chain;
}
