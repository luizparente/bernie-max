/*
 * voice_sentinel_hurt.[ch] - SOUND_SENTINEL_HURT: the sentinel is cracked but stands: a sharp split and a low groan of glass
 */
#include "sound/voice_sentinel_hurt.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sentinel_hurt(Chip *chip, float t)
{
    const float split = noise(chip, 0, 6200.0f) * 0.36f * expf(-t / 0.05f);
    const float groan = saw(chip, 0, 180.0f - 110.0f * t) * 0.14f * fade_out(t, 0.45f);
    return split + groan + sinf(TAU * 1245.0f * t) * 0.1f * expf(-t / 0.12f);
}
