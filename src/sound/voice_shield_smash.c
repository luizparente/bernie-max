/*
 * voice_shield_smash.[ch] - SOUND_SHIELD_SMASH: the shield smashes a cracked snow-brick wall: a hard crack, a deep thump and a rattle of falling bricks
 */
#include "sound/voice_shield_smash.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_shield_smash(Chip *chip, float t)
{
    float out = noise(chip, 0, 2200.0f) * 0.55f * expf(-t / 0.06f) + sinf(TAU * (82.0f - 30.0f * t) * t) * 0.7f * expf(-t / 0.15f);
    const float starts[5] = { 0.1f, 0.17f, 0.24f, 0.33f, 0.43f };
    for (int i = 0; i < 5; i++) {
        const float u = t - starts[i];
        if (u > 0.0f) {
            out += sinf(TAU * (420.0f + 90.0f * (float)i) * u) * 0.22f * expf(-u / 0.03f) + noise(chip, 1, 3000.0f) * 0.2f * expf(-u / 0.025f);
        }
    }
    return out;
}
