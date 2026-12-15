/*
 * voice_snowbank_exit.[ch] - SOUND_SNOWBANK_EXIT: he pops out of a snowbank in a spray of coins: a puff of snow and a bright pop
 */
#include "sound/voice_snowbank_exit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snowbank_exit(Chip *chip, float t)
{
    return noise(chip, 0, 2400.0f) * 0.4f * expf(-t / 0.12f) + sinf(TAU * (300.0f + 600.0f * t) * t) * 0.3f * expf(-t / 0.1f);
}
