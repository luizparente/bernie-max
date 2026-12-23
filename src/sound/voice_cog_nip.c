/*
 * voice_cog_nip.[ch] - SOUND_COG_NIP: its pincers snip shut: two bright clacks of brass
 */
#include "sound/voice_cog_nip.h"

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

float voice_cog_nip(Chip *chip, float t)
{
    const float ring = sinf(TAU * 3400.0f * t) * 0.12f * expf(-t / 0.05f);
    return (tap(chip, t, 0.0f, 1900.0f) + tap(chip, t, 0.07f, 1500.0f) + ring) * fade_out(t, 0.18f);
}
