/*
 * voice_mice_freed.[ch] - SOUND_MICE_FREED: all five mice are free: the music box plays up its comb and they squeak along
 */
#include "sound/voice_mice_freed.h"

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

float voice_mice_freed(Chip *chip, float t)
{
    (void)chip;
    static const float k_tune[6] = { 1046.5f, 1318.5f, 1568.0f, 1318.5f, 1760.0f, 2093.0f };
    float sum = 0.0f;
    for (int i = 0; i < 6; i++) {
        sum += tine(t, 0.13f * (float)i, k_tune[i]);
    }
    const float u = t - 0.82f;
    const float squeak = u > 0.0f ? sinf(TAU * (2200.0f * u + 3800.0f * u * u)) * 0.14f * expf(-u / 0.09f) : 0.0f;
    return (sum + squeak) * fade_out(t, 1.2f);
}
