/*
 * voice_clock_wind.[ch] - SOUND_CLOCK_WIND: the winding key goes round: three turns of the ratchet, each higher
 */
#include "sound/voice_clock_wind.h"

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

float voice_clock_wind(Chip *chip, float t)
{
    float sum = 0.0f;
    for (int turn = 0; turn < 3; turn++) {
        for (int i = 0; i < 4; i++) {
            sum += tap(chip, t, 0.2f * (float)turn + 0.032f * (float)i, 800.0f + 260.0f * (float)turn + 40.0f * (float)i);
        }
    }
    return sum * fade_out(t, 0.6f);
}
