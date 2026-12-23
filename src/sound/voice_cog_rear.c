/*
 * voice_cog_rear.[ch] - SOUND_COG_REAR: the beetle winds itself up to nip: a ratchet of clicks that quicken and climb
 */
#include "sound/voice_cog_rear.h"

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

float voice_cog_rear(Chip *chip, float t)
{
    float sum = 0.0f;
    float at = 0.0f;
    for (int i = 0; i < 7; i++) {
        sum += tap(chip, t, at, 900.0f + 170.0f * (float)i);
        at += 0.075f - 0.007f * (float)i;
    }
    return sum * fade_out(t, 0.38f);
}
