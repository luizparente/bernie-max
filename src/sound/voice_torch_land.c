/*
 * voice_torch_land.[ch] - SOUND_TORCH_LAND: the flame ball comes down and the ground catches: a whump and a crackle of embers.
 */
#include "sound/voice_torch_land.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_torch_land(Chip *chip, float t)
{
    const float crackle = sinf(TAU * 47.0f * t) > 0.6f ? 1.0f : 0.25f;
    return sinf(TAU * 95.0f * t) * expf(-t / 0.1f) * 0.7f + noise(chip, 0, 5000.0f) * crackle * expf(-t / 0.3f) * 0.4f;
}
