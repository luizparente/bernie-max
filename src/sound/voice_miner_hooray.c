/*
 * voice_miner_hooray.[ch] - SOUND_MINER_HOORAY: a freed miner waves his pick for joy: two quick bright 'hey' notes.
 */
#include "sound/voice_miner_hooray.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_miner_hooray(Chip *chip, float t)
{
    (void)chip;
    float out = 0.0f;
    static const float k_notes[2] = { 440.0f, 587.0f };
    for (int k = 0; k < 2; k++) {
        const float u = t - (float)k * 0.12f;
        out += u > 0.0f ? (sinf(TAU * k_notes[k] * u) + 0.3f * sinf(TAU * k_notes[k] * 2.0f * u)) * fade_in(u, 0.01f) * expf(-u / 0.1f) * 0.35f : 0.0f;
    }
    return out;
}
