/*
 * voice_hag_wail.[ch] - SOUND_HAG_WAIL: beaten: a long wail sliding down
 */
#include "sound/voice_hag_wail.h"

#include <math.h>

#include "core/mathutil.h"

float voice_hag_wail(Chip *chip, float t)
{
    const float u = clampf(t / 1.6f, 0.0f, 1.0f);
    const float f = 920.0f - 660.0f * u + 40.0f * sinf(TAU * 7.0f * t);
    return (pulse(chip, 0, f, 0.3f) * 0.35f + sine(chip, 1, f * 0.5f) * 0.35f) * fade_in(t, 0.05f) * fade_out(t, 1.65f) * 1.5f;
}
