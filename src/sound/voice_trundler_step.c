/*
 * voice_trundler_step.[ch] - SOUND_TRUNDLER_STEP: a tin soldier's clockwork step: two tiny ticks, mild because it is frequent.
 */
#include "sound/voice_trundler_step.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_trundler_step(Chip *chip, float t)
{
    const float second = t - 0.045f;
    const float one = noise(chip, 0, 6000.0f) * 0.5f * expf(-t / 0.008f) + sinf(TAU * 2200.0f * t) * expf(-t / 0.01f) * 0.4f;
    const float two = second > 0.0f ? sinf(TAU * 2600.0f * second) * expf(-second / 0.01f) * 0.35f : 0.0f;
    return one + two;
}
