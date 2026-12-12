/*
 * voice_cannon_swirl.[ch] - SOUND_CANNON_SWIRL: the charged swirl is let go: a big fat 'whoomp' that sweeps up into a swirling sparkle of mint.
 */
#include "sound/voice_cannon_swirl.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cannon_swirl(Chip *chip, float t)
{
    (void)chip;
    const float whoomp = sinf(TAU * (150.0f - 250.0f * minf(t, 0.15f)) * t) * fade_in(t, 0.003f) * expf(-t / 0.11f);
    const float sweep = sinf(TAU * (500.0f + 2400.0f * minf(t / 0.35f, 1.0f)) * t) * fade_in(t, 0.02f) * expf(-t / 0.22f) * 0.4f;
    const float sparkle = sinf(TAU * 2640.0f * t) * expf(-t / 0.06f) * 0.15f * (0.5f + 0.5f * sinf(TAU * 30.0f * t));
    return whoomp + sweep + sparkle;
}
