/*
 * voice_wind_gust.[ch] - SOUND_WIND_GUST: a gust is coming: a howl that climbs and swells, then falls away
 */
#include "sound/voice_wind_gust.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_wind_gust(Chip *chip, float t)
{
    const float rise = t < 1.7f ? t / 1.7f : 1.0f - (t - 1.7f) / 0.7f;
    const float pitch = 330.0f + 330.0f * rise * rise;
    const float howl = sinf(TAU * pitch * t + 3.0f * sinf(TAU * 5.0f * t)) * 0.32f + sinf(TAU * pitch * 1.5f * t) * 0.12f;
    const float hiss = noise(chip, 0, 2600.0f) * 0.3f;
    return (howl + hiss) * rise * rise * fade_in(t, 0.2f);
}
