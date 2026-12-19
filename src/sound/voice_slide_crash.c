/*
 * voice_slide_crash.[ch] - SOUND_SLIDE_CRASH: the wall of snow crashes into the ramp: a colossal boom, a roar of snow and ice coming down
 */
#include "sound/voice_slide_crash.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_crash(Chip *chip, float t)
{
    const float boom = sinf(TAU * (46.0f - 14.0f * t) * t) * 0.9f * expf(-t / 0.4f);
    const float roar = noise(chip, 0, 500.0f) * 0.8f * expf(-t / 0.5f);
    const float crack = noise(chip, 1, 2500.0f) * 0.4f * expf(-t / 0.12f);
    const float debris = noise(chip, 2, 1600.0f) * 0.3f * fade_in(t, 0.2f) * fade_out(t, 1.4f) * (0.5f + 0.5f * sinf(TAU * 11.0f * t));
    return boom + roar + crack + debris;
}
