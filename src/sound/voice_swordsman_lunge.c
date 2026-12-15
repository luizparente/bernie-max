/*
 * voice_swordsman_lunge.[ch] - SOUND_SWORDSMAN_LUNGE: a Bone Swordsman lunges: a hard whoosh ending in a ringing clang
 */
#include "sound/voice_swordsman_lunge.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_swordsman_lunge(Chip *chip, float t)
{
    const float whoosh = noise(chip, 0, 2200.0f) * 0.5f * (t < 0.14f ? t / 0.14f : expf(-(t - 0.14f) / 0.05f));
    const float clang = t > 0.14f ? (sinf(TAU * 2300.0f * (t - 0.14f)) * 0.35f + sinf(TAU * 3100.0f * (t - 0.14f)) * 0.2f) * expf(-(t - 0.14f) / 0.08f) : 0.0f;
    return whoosh + clang;
}
