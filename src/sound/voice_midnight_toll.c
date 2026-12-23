/*
 * voice_midnight_toll.[ch] - SOUND_MIDNIGHT_TOLL: the great bell tolls midnight: one vast, slow stroke
 */
#include "sound/voice_midnight_toll.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

/* A struck bell of pitch `f`: its partials are not in tune with each other, the high ones dying first. */
static float bell(float f, float t, float ring)
{
    if (t < 0.0f) {
        return 0.0f;
    }
    return sinf(TAU * f * t) * 0.34f * expf(-t / ring) + sinf(TAU * f * 2.76f * t) * 0.16f * expf(-t / (ring * 0.5f)) +
           sinf(TAU * f * 5.4f * t) * 0.07f * expf(-t / (ring * 0.25f));
}

float voice_midnight_toll(Chip *chip, float t)
{
    const float hum = sinf(TAU * 65.4f * t) * 0.24f * expf(-t / 1.3f);
    const float clapper = noise(chip, 0, 2400.0f) * 0.2f * expf(-t / 0.025f);
    return (bell(130.8f, t, 1.1f) + bell(196.0f, t, 0.7f) * 0.5f + hum + clapper) * fade_in(t, 0.004f) * fade_out(t, 2.2f);
}
