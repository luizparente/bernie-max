/*
 * voice_brass_panel.[ch] - SOUND_BRASS_PANEL: a brass panel grinds up into the roof and seats with a clunk
 */
#include "sound/voice_brass_panel.h"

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

float voice_brass_panel(Chip *chip, float t)
{
    const float grind = (noise(chip, 0, 260.0f) * 0.22f + saw(chip, 0, 64.0f) * 0.1f) * fade_in(t, 0.05f) * fade_out(t, 0.8f);
    const float squeal = sinf(TAU * (610.0f + 40.0f * sinf(TAU * 7.0f * t)) * t) * 0.07f * fade_out(t, 0.7f);
    return (grind + squeal + tap(chip, t, 0.76f, 230.0f) * 1.3f) * fade_out(t, 0.9f);
}
