/*
 * voice_wanderer_rise.[ch] - SOUND_WANDERER_RISE: a heap of bones rises: a clatter of bones sliding and knocking together, climbing
 */
#include "sound/voice_wanderer_rise.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_wanderer_rise(Chip *chip, float t)
{
    const float tick = fmodf(t * 22.0f, 1.0f);
    return (noise(chip, 0, 5200.0f) * expf(-tick / 0.12f) * 0.5f + sinf(TAU * (420.0f + 700.0f * t) * t) * 0.2f * expf(-tick / 0.2f)) * fade_out(t, 0.85f);
}
