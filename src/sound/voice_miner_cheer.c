/*
 * voice_miner_cheer.[ch] - SOUND_MINER_CHEER: a trapped miner is free: three rising, hearty 'hoo' notes.
 */
#include "sound/voice_miner_cheer.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_miner_cheer(Chip *chip, float t)
{
    (void)chip;
    float out = 0.0f;
    static const float k_notes[3] = { 330.0f, 392.0f, 494.0f };
    for (int k = 0; k < 3; k++) {
        const float u = t - (float)k * 0.2f;
        out += u > 0.0f ? (sinf(TAU * k_notes[k] * u) + 0.4f * sinf(TAU * k_notes[k] * 2.0f * u)) * fade_in(u, 0.02f) * expf(-u / 0.18f) * 0.3f : 0.0f;
    }
    return out;
}
