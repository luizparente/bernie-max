/*
 * voice_sentry_launch.[ch] - SOUND_SENTRY_LAUNCH: it is thrown out on its spring: a rising boing and a rush of air
 */
#include "sound/voice_sentry_launch.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sentry_launch(Chip *chip, float t)
{
    const float boing = sinf(TAU * (180.0f * t + 900.0f * t * t + 5.0f * sinf(TAU * 26.0f * t))) * 0.34f * expf(-t / 0.22f);
    const float air = noise(chip, 0, 2400.0f) * 0.14f * fade_in(t, 0.12f);
    return (boing + air) * fade_in(t, 0.003f) * fade_out(t, 0.34f);
}
