/*
 * voice_halls_icicle.[ch] - SOUND_HALLS_ICICLE: an icicle chandelier is bumped: a sharp clink of hanging ice
 */
#include "sound/voice_halls_icicle.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_icicle(Chip *chip, float t)
{
    const float a = sinf(TAU * 2217.0f * t) * 0.22f * expf(-t / 0.07f) + sinf(TAU * 3520.0f * t) * 0.14f * expf(-t / 0.05f);
    return a + noise(chip, 0, 8000.0f) * 0.14f * expf(-t / 0.025f);
}
