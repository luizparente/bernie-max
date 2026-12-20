/*
 * voice_scarecrow_lunge.[ch] - SOUND_SCARECROW_LUNGE: the scarecrow stabs: a fast whoosh of air and a hollow wooden thud
 */
#include "sound/voice_scarecrow_lunge.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_scarecrow_lunge(Chip *chip, float t)
{
    const float whoosh = noise(chip, 0, 1800.0f + 4200.0f * t) * 0.55f * sinf(3.14159f * clampf(t / 0.18f, 0.0f, 1.0f));
    const float thud = t > 0.12f ? sinf(TAU * 95.0f * t) * 0.5f * expf(-(t - 0.12f) / 0.06f) : 0.0f;
    return whoosh + thud;
}
