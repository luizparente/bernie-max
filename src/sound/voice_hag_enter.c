/*
 * voice_hag_enter.[ch] - SOUND_HAG_ENTER: she sweeps in on the broom
 */
#include "sound/voice_hag_enter.h"

#include <math.h>

#include "core/mathutil.h"

float voice_hag_enter(Chip *chip, float t)
{
    const float u = clampf(t / 0.9f, 0.0f, 1.0f);
    const float wind = noise(chip, 0, 600.0f + 5200.0f * sinf(3.14159265f * u)) * 0.55f * sinf(3.14159265f * u);
    return wind + pulse(chip, 0, 180.0f + 420.0f * u, 0.125f) * 0.2f * fade_in(t, 0.2f) * fade_out(t, 0.9f);
}
