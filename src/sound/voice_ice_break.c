/*
 * voice_ice_break.[ch] - SOUND_ICE_BREAK: the thin ice gives way: a splintering crunch and a drop into water.
 */
#include "sound/voice_ice_break.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_ice_break(Chip *chip, float t)
{
    chip->smooth += (0.4f * expf(-t / 0.1f) + 0.05f) * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float crunch = chip->smooth * 2.6f * fade_in(t, 0.002f) * expf(-t / 0.16f);
    const float shards = noise(chip, 1, 8000.0f) * 0.35f * expf(-t / 0.1f) * (0.5f + 0.5f * sinf(TAU * 55.0f * t));
    const float dunk = (t > 0.1f) ? sinf(TAU * (70.0f + 120.0f * expf(-14.0f * (t - 0.1f))) * (t - 0.1f)) * expf(-(t - 0.1f) / 0.18f) : 0.0f;
    return 0.8f * crunch + shards + 0.7f * dunk;
}
