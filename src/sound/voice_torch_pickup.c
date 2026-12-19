/*
 * voice_torch_pickup.[ch] - SOUND_TORCH_PICKUP: he pulls the Miner's Torch from its bracket: three warm rising notes over a crackle of flame.
 */
#include "sound/voice_torch_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_torch_pickup(Chip *chip, float t)
{
    float out = noise(chip, 0, 7000.0f) * expf(-t / 0.4f) * 0.12f;
    static const float k_notes[3] = { 523.0f, 659.0f, 784.0f };
    for (int k = 0; k < 3; k++) {
        const float u = t - (float)k * 0.12f;
        out += u > 0.0f ? sinf(TAU * k_notes[k] * u) * fade_in(u, 0.005f) * expf(-u / 0.25f) * 0.35f : 0.0f;
    }
    return out;
}
