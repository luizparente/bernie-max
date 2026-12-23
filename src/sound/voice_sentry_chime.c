/*
 * voice_sentry_chime.[ch] - SOUND_SENTRY_CHIME: a Cuckoo Sentry's door flaps open: two sour music-box notes, the warning
 */
#include "sound/voice_sentry_chime.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

/* A music box tooth plucked at `at` seconds. */
static float tine(float t, float at, float f)
{
    const float u = t - at;
    if (u < 0.0f) {
        return 0.0f;
    }
    return (sinf(TAU * f * u) * 0.32f + sinf(TAU * f * 3.99f * u) * 0.09f * expf(-u / 0.05f)) * expf(-u / 0.28f) * fade_in(u, 0.002f);
}

float voice_sentry_chime(Chip *chip, float t)
{
    (void)chip;
    return (tine(t, 0.0f, 1318.5f) + tine(t, 0.2f, 1046.5f) + tine(t, 0.2f, 1108.7f) * 0.35f) * fade_out(t, 0.55f);
}
