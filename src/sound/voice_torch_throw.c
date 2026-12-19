/*
 * voice_torch_throw.[ch] - SOUND_TORCH_THROW: the Torch's flame ball leaves his hand: a soft fiery whoosh.
 */
#include "sound/voice_torch_throw.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_torch_throw(Chip *chip, float t)
{
    return noise(chip, 0, 2600.0f) * fade_in(t, 0.02f) * expf(-t / 0.12f) * 0.5f + sinf(TAU * (300.0f + 700.0f * t) * t) * expf(-t / 0.1f) * 0.2f;
}
