/*
 * voice_cannon_charged.[ch] - SOUND_CANNON_CHARGED: the cannon is fully charged: a clear, bright 'ting-ting' like a spoon on a candy jar.
 */
#include "sound/voice_cannon_charged.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cannon_charged(Chip *chip, float t)
{
    (void)chip;
    const float a = sinf(TAU * 1760.0f * t) * expf(-t / 0.07f);
    const float s = t - 0.09f;
    const float b = s > 0.0f ? sinf(TAU * 2349.0f * s) * expf(-s / 0.09f) : 0.0f;
    return (a + b) * fade_in(t, 0.002f) * 0.7f + 0.3f * sinf(TAU * 3520.0f * t) * expf(-t / 0.03f);
}
