/*
 * voice_knight_hit.[ch] - SOUND_KNIGHT_HIT: an ice knight falls to the second blow: a ringing clang, a heavy crash and a rain of ice shards
 */
#include "sound/voice_knight_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_knight_hit(Chip *chip, float t)
{
    float out = (sinf(TAU * 690.0f * t) * 0.45f + sinf(TAU * 1480.0f * t) * 0.25f) * expf(-t / 0.18f);
    out += sinf(TAU * (96.0f - 40.0f * t) * t) * 0.6f * expf(-t / 0.12f);
    out += noise(chip, 0, 2400.0f) * 0.35f * expf(-t / 0.14f);
    const float starts[4] = { 0.1f, 0.18f, 0.27f, 0.38f };
    const float freqs[4] = { 2600.0f, 3400.0f, 4200.0f, 3000.0f };
    for (int i = 0; i < 4; i++) {
        const float u = t - starts[i];
        if (u > 0.0f) {
            out += sinf(TAU * freqs[i] * u) * 0.15f * expf(-u / 0.07f);
        }
    }
    return out;
}
