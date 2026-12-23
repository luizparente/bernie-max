/*
 * voice_gargoyle_hurt.[ch] - SOUND_GARGOYLE_HURT: the first blow: a stone grunt and its bell knocked askew
 */
#include "sound/voice_gargoyle_hurt.h"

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

float voice_gargoyle_hurt(Chip *chip, float t)
{
    const float grunt = saw(chip, 0, 118.0f - 70.0f * t) * 0.24f * expf(-t / 0.16f);
    return (grunt + bell(466.0f, t - 0.03f, 0.18f) * 0.7f + noise(chip, 0, 900.0f) * 0.2f * expf(-t / 0.08f)) * fade_in(t, 0.003f) * fade_out(t, 0.45f);
}
