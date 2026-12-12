/*
 * voice_cage_crack.[ch] - SOUND_CAGE_CRACK: a toy-crate cage is struck: wood splinters and a latch gives with a 'krk'.
 */
#include "sound/voice_cage_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cage_crack(Chip *chip, float t)
{
    return noise(chip, 0, 3500.0f) * 0.5f * expf(-t / 0.08f) + sinf(TAU * 400.0f * t) * expf(-t / 0.05f) * 0.5f + (t > 0.15f ? noise(chip, 1, 2000.0f) * 0.3f * expf(-(t - 0.15f) / 0.06f) : 0.0f);
}
