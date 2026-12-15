/*
 * voice_icicle_shatter.[ch] - SOUND_ICICLE_SHATTER: an icicle cluster shatters on the ground: a bright crash and a scatter of shards
 */
#include "sound/voice_icicle_shatter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_icicle_shatter(Chip *chip, float t)
{
    const float crash = noise(chip, 0, 7000.0f) * 0.6f * expf(-t / 0.05f);
    const float shards = (sinf(TAU * 4100.0f * t) * 0.25f + sinf(TAU * 5600.0f * t + 1.0f) * 0.2f) * expf(-t / 0.14f) * (0.6f + 0.4f * sinf(TAU * 41.0f * t));
    return crash + shards;
}
