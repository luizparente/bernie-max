/*
 * voice_brute_swing.[ch] - SOUND_BRUTE_SWING: the hook comes down: a heavy whoosh and an iron clang on the floor
 */
#include "sound/voice_brute_swing.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_brute_swing(Chip *chip, float t)
{
    const float whoosh = noise(chip, 0, 900.0f + 3000.0f * t) * 0.5f * sinf(3.14159f * clampf(t / 0.3f, 0.0f, 1.0f));
    const float clang = t > 0.25f ? (sinf(TAU * 210.0f * t) * 0.45f + sinf(TAU * 1130.0f * t) * 0.2f) * expf(-(t - 0.25f) / 0.12f) : 0.0f;
    return whoosh + clang;
}
