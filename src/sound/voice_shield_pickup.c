/*
 * voice_shield_pickup.[ch] - SOUND_SHIELD_PICKUP: he takes up the Holly Shield: a wooden knock and a bright three-note holly-bell arpeggio
 */
#include "sound/voice_shield_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_shield_pickup(Chip *chip, float t)
{
    float out = sinf(TAU * 150.0f * t) * 0.5f * expf(-t / 0.05f) + noise(chip, 0, 1500.0f) * 0.2f * expf(-t / 0.03f);
    const float starts[3] = { 0.08f, 0.2f, 0.32f };
    const float freqs[3] = { 784.0f, 988.0f, 1319.0f };
    for (int i = 0; i < 3; i++) {
        const float u = t - starts[i];
        if (u > 0.0f) {
            out += (sinf(TAU * freqs[i] * u) * 0.4f + sinf(TAU * freqs[i] * 2.0f * u) * 0.12f) * expf(-u / 0.22f);
        }
    }
    return out;
}
