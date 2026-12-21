/*
 * voice_fort_lever.[ch] - SOUND_FORT_LEVER: a lever box thrown: an iron click, then a hollow thunk of the mechanism
 */
#include "sound/voice_fort_lever.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_fort_lever(Chip *chip, float t)
{
    float out = pulse(chip, 0, 1300.0f, 0.5f) * 0.3f * expf(-t / 0.012f) + noise(chip, 0, 4000.0f) * 0.25f * expf(-t / 0.015f);
    const float u = t - 0.07f;
    if (u > 0.0f) {
        out += sinf(TAU * (120.0f - 40.0f * u) * u) * 0.65f * expf(-u / 0.09f) + noise(chip, 1, 1200.0f) * 0.15f * expf(-u / 0.05f);
    }
    return out;
}
