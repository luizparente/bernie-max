/*
 * voice_banner_shatter.[ch] - SOUND_BANNER_SHATTER: the Baron's banner shatters at the keep's top: a glassy crash of ice and a bright shimmer
 */
#include "sound/voice_banner_shatter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_banner_shatter(Chip *chip, float t)
{
    float out = noise(chip, 0, 7000.0f) * 0.4f * expf(-t / 0.12f);
    for (int i = 0; i < 7; i++) {
        const float u = t - 0.03f * (float)i;
        if (u > 0.0f) {
            out += sinf(TAU * (1800.0f + 430.0f * (float)i) * u) * 0.1f * expf(-u / 0.12f);
        }
    }
    out += sinf(TAU * 1320.0f * t) * 0.1f * fade_in(t, 0.2f) * fade_out(t, 1.0f);
    return out;
}
