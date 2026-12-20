/*
 * voice_calf_bleat.[ch] - SOUND_CALF_BLEAT: a freed calf bleats for joy as it hops: a short, high, wobbling bleat
 */
#include "sound/voice_calf_bleat.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_calf_bleat(Chip *chip, float t)
{
    const float f = 700.0f + 160.0f * sinf(TAU * 9.0f * t) + 220.0f * clampf(t / 0.12f, 0.0f, 1.0f);
    return (pulse(chip, 0, f, 0.3f) * 0.24f + pulse(chip, 1, f * 2.0f, 0.5f) * 0.06f) * fade_out(t, 0.3f) * fade_in(t, 0.015f);
}
