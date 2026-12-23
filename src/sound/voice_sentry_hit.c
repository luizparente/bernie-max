/*
 * voice_sentry_hit.[ch] - SOUND_SENTRY_HIT: the cuckoo is struck: a cracked two-note squawk and splintering wood
 */
#include "sound/voice_sentry_hit.h"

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

float voice_sentry_hit(Chip *chip, float t)
{
    const float squawk = pulse_at(t < 0.13f ? 990.0f - 900.0f * t : 660.0f - 500.0f * t, t, 0.25f) * 0.2f * expf(-t / 0.2f);
    const float wood = tap(chip, t, 0.0f, 420.0f) + tap(chip, t, 0.08f, 610.0f) * 0.7f + tap(chip, t, 0.19f, 380.0f) * 0.5f;
    return (squawk + wood) * fade_in(t, 0.002f) * fade_out(t, 0.4f);
}
