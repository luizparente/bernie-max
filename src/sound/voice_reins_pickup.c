/*
 * voice_reins_pickup.[ch] - SOUND_REINS_PICKUP: he takes the Golden Reins: a warm rising run of three golden bells and a leather creak
 */
#include "sound/voice_reins_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_reins_pickup(Chip *chip, float t)
{
    const float f = t < 0.14f ? 523.0f : (t < 0.28f ? 659.0f : 784.0f);
    const float bell = (sinf(TAU * f * t) * 0.35f + sinf(TAU * f * 2.0f * t) * 0.12f + sinf(TAU * f * 3.01f * t) * 0.05f) * expf(-fmodf(t, 0.14f) / 0.12f) * fade_out(t, 0.7f);
    return bell + noise(chip, 0, 900.0f) * 0.12f * (0.5f + 0.5f * sinf(TAU * 21.0f * t)) * fade_out(t, 0.5f);
}
