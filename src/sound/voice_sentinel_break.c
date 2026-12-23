/*
 * voice_sentinel_break.[ch] - SOUND_SENTINEL_BREAK: the sentinel is felled: the whole statue bursting into shards
 */
#include "sound/voice_sentinel_break.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sentinel_break(Chip *chip, float t)
{
    const float burst = noise(chip, 0, 9000.0f - 5000.0f * t) * 0.36f * expf(-t / 0.18f);
    const float boom = sinf(TAU * 92.0f * t) * 0.34f * expf(-t / 0.12f);
    const float shards = (sinf(TAU * 2489.0f * t) * pulse_at(23.0f, t, 0.3f) + sinf(TAU * 3322.0f * t) * pulse_at(17.0f, t, 0.3f)) * 0.1f * fade_out(t, 0.8f);
    return burst + boom + shards;
}
