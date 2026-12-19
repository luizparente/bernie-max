/*
 * voice_torch_stream.[ch] - SOUND_TORCH_STREAM: the held Torch sends a stream of flame: a long, low roar.
 */
#include "sound/voice_torch_stream.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_torch_stream(Chip *chip, float t)
{
    return noise(chip, 0, 2000.0f + 800.0f * sinf(TAU * 11.0f * t)) * sinf((TAU / 2.0f) * t / 0.7f) * 0.55f + sinf(TAU * 110.0f * t) * sinf((TAU / 2.0f) * t / 0.7f) * 0.15f;
}
