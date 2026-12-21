/*
 * voice_seals_freed.[ch] - SOUND_SEALS_FREED: all five seal pups are free: a rising fanfare of icy bells and a happy bark
 */
#include "sound/voice_seals_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_seals_freed(Chip *chip, float t)
{
    (void)chip;
    const float f[5] = { 784.0f, 988.0f, 1175.0f, 1319.0f, 1568.0f };
    float sum = 0.0f;
    for (int i = 0; i < 5; i++) {
        const float u = t - 0.12f * (float)i;
        sum += u > 0.0f ? sinf(TAU * f[i] * u) * expf(-u * 5.0f) * fade_in(u, 0.003f) : 0.0f;
    }
    const float bark = t > 0.7f ? sinf(TAU * (640.0f - 180.0f * (t - 0.7f)) * (t - 0.7f)) * 0.2f * expf(-(t - 0.7f) * 14.0f) : 0.0f;
    return sum * 0.16f + bark;
}
