/*
 * voice_chest_open.[ch] - SOUND_CHEST_OPEN: an ore chest breaks open in the wall: a crack of stone and a shower of coins.
 */
#include "sound/voice_chest_open.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_chest_open(Chip *chip, float t)
{
    float out = noise(chip, 0, 3000.0f) * expf(-t / 0.04f) * 0.5f;
    for (int k = 0; k < 5; k++) {
        const float u = t - 0.08f - (float)k * 0.05f;
        out += u > 0.0f ? sinf(TAU * (2200.0f + 260.0f * (float)k) * u) * expf(-u / 0.05f) * 0.25f : 0.0f;
    }
    return out;
}
