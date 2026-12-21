/*
 * voice_snowling_clank.[ch] - SOUND_SNOWLING_CLANK: a snowling's bucket helm clanks on a step: a short tin ring with a tick
 */
#include "sound/voice_snowling_clank.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snowling_clank(Chip *chip, float t)
{
    return (sinf(TAU * 1180.0f * t) * 0.5f + sinf(TAU * 1860.0f * t) * 0.3f) * expf(-t / 0.05f) + noise(chip, 0, 5000.0f) * 0.2f * expf(-t / 0.012f);
}
