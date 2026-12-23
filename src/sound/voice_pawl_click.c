/*
 * voice_pawl_click.[ch] - SOUND_PAWL_CLICK: a spring pawl draws back with a click: the warning
 */
#include "sound/voice_pawl_click.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

/* A dry tap at `at` seconds: a wooden or brass click of pitch `f`. */
static float tap(Chip *chip, float t, float at, float f)
{
    const float u = t - at;
    if (u < 0.0f) {
        return 0.0f;
    }
    return (noise(chip, 0, 7000.0f) * 0.3f + sinf(TAU * f * u) * 0.45f) * expf(-u / 0.012f) * fade_in(u, 0.001f);
}

float voice_pawl_click(Chip *chip, float t)
{
    return (tap(chip, t, 0.0f, 3200.0f) + tap(chip, t, 0.05f, 3600.0f) * 0.8f) * fade_out(t, 0.12f);
}
