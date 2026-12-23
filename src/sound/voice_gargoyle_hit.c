/*
 * voice_gargoyle_hit.[ch] - SOUND_GARGOYLE_HIT: the gargoyle is thrown: stone cracking apart and the bell tumbling after
 */
#include "sound/voice_gargoyle_hit.h"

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

float voice_gargoyle_hit(Chip *chip, float t)
{
    const float crack = noise(chip, 0, 5200.0f) * 0.3f * expf(-t / 0.05f) + noise(chip, 1, 600.0f) * 0.28f * expf(-t / 0.2f);
    const float peal = bell(262.0f, t - 0.1f, 0.22f) + bell(208.0f, t - 0.32f, 0.2f) * 0.8f + bell(175.0f, t - 0.56f, 0.16f) * 0.6f;
    return (crack + peal) * fade_in(t, 0.002f) * fade_out(t, 0.9f);
}
