/*
 * voice_snowling_hit.[ch] - SOUND_SNOWLING_HIT: a snowling is struck: its bucket flies off with three falling clanks and a puff of snow
 */
#include "sound/voice_snowling_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snowling_hit(Chip *chip, float t)
{
    float out = noise(chip, 0, 900.0f) * 0.3f * expf(-t / 0.07f);
    const float starts[3] = { 0.0f, 0.09f, 0.19f };
    const float freqs[3] = { 1250.0f, 1010.0f, 820.0f };
    for (int i = 0; i < 3; i++) {
        const float u = t - starts[i];
        if (u > 0.0f) {
            out += (sinf(TAU * freqs[i] * u) * 0.5f + sinf(TAU * freqs[i] * 1.6f * u) * 0.2f) * expf(-u / 0.05f) * (1.0f - 0.25f * (float)i);
        }
    }
    return out;
}
