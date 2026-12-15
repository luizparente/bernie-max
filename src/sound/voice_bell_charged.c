/*
 * voice_bell_charged.[ch] - SOUND_BELL_CHARGED: the charged ring: a deep bell tolling under a wide, slow wave of chimes
 */
#include "sound/voice_bell_charged.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bell_charged(Chip *chip, float t)
{
    const float bong = (sinf(TAU * 440.0f * t) * 0.4f + sinf(TAU * 1210.0f * t) * 0.14f) * expf(-t / 0.7f);
    const float chimes = (sinf(TAU * 1318.0f * t) * 0.22f + sinf(TAU * 1760.0f * (t > 0.1f ? t - 0.1f : 0.0f)) * 0.2f + sinf(TAU * 2637.0f * (t > 0.2f ? t - 0.2f : 0.0f)) * 0.16f) * expf(-t / 0.6f);
    return bong + chimes + noise(chip, 0, 6000.0f) * 0.1f * expf(-t / 0.3f);
}
