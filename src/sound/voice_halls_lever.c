/*
 * voice_halls_lever.[ch] - SOUND_HALLS_LEVER: a silver lever is thrown: a clunk and a small bright latch
 */
#include "sound/voice_halls_lever.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_lever(Chip *chip, float t)
{
    const float clunk = sinf(TAU * 160.0f * t) * 0.36f * expf(-t / 0.05f) + noise(chip, 0, 2000.0f) * 0.2f * expf(-t / 0.02f);
    const float latch = t < 0.11f ? 0.0f : sinf(TAU * 1397.0f * (t - 0.11f)) * 0.22f * expf(-(t - 0.11f) / 0.06f);
    return clunk + latch;
}
