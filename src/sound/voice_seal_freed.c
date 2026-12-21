/*
 * voice_seal_freed.[ch] - SOUND_SEAL_FREED: a seal pup breaks free: the ice bursting, and two happy barks
 */
#include "sound/voice_seal_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_seal_freed(Chip *chip, float t)
{
    const float burst = noise(chip, 0, 6000.0f) * 0.3f * expf(-t * 22.0f) * fade_in(t, 0.002f);
    const float bark1 = t > 0.12f ? sinf(TAU * (520.0f - 200.0f * (t - 0.12f)) * (t - 0.12f)) * 0.22f * expf(-(t - 0.12f) * 18.0f) : 0.0f;
    const float bark2 = t > 0.3f ? sinf(TAU * (580.0f - 200.0f * (t - 0.3f)) * (t - 0.3f)) * 0.22f * expf(-(t - 0.3f) * 18.0f) : 0.0f;
    return burst + bark1 + bark2;
}
