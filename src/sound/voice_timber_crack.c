/*
 * voice_timber_crack.[ch] - SOUND_TIMBER_CRACK: old timber gives way under him: a snap and a long splintering creak.
 */
#include "sound/voice_timber_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_timber_crack(Chip *chip, float t)
{
    return noise(chip, 0, 4000.0f) * expf(-t / 0.02f) * 0.7f + sinf(TAU * (210.0f - 100.0f * t) * t) * expf(-t / 0.3f) * 0.4f;
}
