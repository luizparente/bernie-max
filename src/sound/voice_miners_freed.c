/*
 * voice_miners_freed.[ch] - SOUND_MINERS_FREED: all five miners are free: a warm, hearty rising chord and a shower of coin chimes.
 */
#include "sound/voice_miners_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_miners_freed(Chip *chip, float t)
{
    (void)chip;
    float out = 0.0f;
    static const float k_chord[4] = { 247.0f, 330.0f, 392.0f, 494.0f };
    for (int k = 0; k < 4; k++) {
        const float u = t - (float)k * 0.1f;
        out += u > 0.0f ? (sinf(TAU * k_chord[k] * u) + 0.4f * sinf(TAU * k_chord[k] * 2.0f * u)) * fade_in(u, 0.02f) * expf(-u / 0.5f) * 0.22f : 0.0f;
    }
    for (int k = 0; k < 6; k++) {
        const float u = t - 0.4f - (float)k * 0.09f;
        out += u > 0.0f ? sinf(TAU * (1800.0f + 230.0f * (float)k) * u) * expf(-u / 0.06f) * 0.18f : 0.0f;
    }
    return out;
}
