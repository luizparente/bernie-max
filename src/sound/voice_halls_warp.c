/*
 * voice_halls_warp.[ch] - SOUND_HALLS_WARP: a mirror takes him in: a shimmering dive through glass
 */
#include "sound/voice_halls_warp.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_warp(Chip *chip, float t)
{
    const float f = 1400.0f - 1700.0f * t;
    const float dive = sinf(TAU * f * t) * (0.6f + 0.4f * sinf(TAU * 27.0f * t)) * 0.26f * fade_in(t, 0.02f) * fade_out(t, 0.6f);
    return dive + noise(chip, 0, 6000.0f) * 0.08f * fade_out(t, 0.4f);
}
