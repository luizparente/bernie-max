/*
 * voice_sentinel_step.[ch] - SOUND_SENTINEL_STEP: a glass sentinel steps: a heavy glassy thud that rings
 */
#include "sound/voice_sentinel_step.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sentinel_step(Chip *chip, float t)
{
    const float thud = sinf(TAU * (86.0f - 60.0f * t) * t) * 0.5f * expf(-t / 0.09f);
    const float ring = sinf(TAU * 740.0f * t) * 0.09f * expf(-t / 0.1f);
    return thud + ring + noise(chip, 0, 1400.0f) * 0.14f * expf(-t / 0.04f);
}
