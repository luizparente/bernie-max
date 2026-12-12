/*
 * voice_workshop_wind_down.[ch] - SOUND_WORKSHOP_WIND_DOWN: the machinery winds down as the last belt carries him out: a falling whine, slowing clunks and a long sigh of steam.
 */
#include "sound/voice_workshop_wind_down.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_workshop_wind_down(Chip *chip, float t)
{
    const float u = t / 1.2f;
    const float whine = saw(chip, 0, 320.0f * (1.0f - 0.85f * u)) * 0.3f;
    const float clunk = sinf(TAU * (6.0f - 4.5f * u) * t) > 0.92f ? noise(chip, 0, 700.0f) * 0.5f : 0.0f;
    return (whine + clunk + noise(chip, 1, 5000.0f) * 0.15f * u) * fade_in(t, 0.04f) * fade_out(t, 1.2f);
}
