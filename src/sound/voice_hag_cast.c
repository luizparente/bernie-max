/*
 * voice_hag_cast.[ch] - SOUND_HAG_CAST: the wand gathers its light: a hum climbing
 */
#include "sound/voice_hag_cast.h"

#include <math.h>

#include "core/mathutil.h"

float voice_hag_cast(Chip *chip, float t)
{
    const float u = clampf(t / 0.8f, 0.0f, 1.0f);
    const float hum = saw(chip, 0, 90.0f + 240.0f * u * u) * 0.3f + pulse(chip, 1, 360.0f + 960.0f * u * u, 0.125f) * 0.2f;
    return hum * (0.7f + 0.3f * sinf(TAU * (8.0f + 20.0f * u) * t)) * fade_in(t, 0.2f) * fade_out(t, 0.85f) * 1.8f;
}
