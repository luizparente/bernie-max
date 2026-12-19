/*
 * voice_torch_hit.[ch] - SOUND_TORCH_HIT: the Torch's fire catches an enemy: a sizzle and a pop.
 */
#include "sound/voice_torch_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_torch_hit(Chip *chip, float t)
{
    return noise(chip, 0, 7000.0f) * expf(-t / 0.1f) * 0.5f + sinf(TAU * (500.0f + 1400.0f * t) * t) * expf(-t / 0.05f) * 0.35f;
}
