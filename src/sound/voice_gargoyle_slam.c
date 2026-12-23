/*
 * voice_gargoyle_slam.[ch] - SOUND_GARGOYLE_SLAM: the hammer strikes its bell: one great clang
 */
#include "sound/voice_gargoyle_slam.h"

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

float voice_gargoyle_slam(Chip *chip, float t)
{
    const float hit = noise(chip, 0, 4200.0f) * 0.3f * expf(-t / 0.02f);
    return (bell(233.0f, t, 0.45f) + bell(311.0f, t, 0.3f) * 0.5f + hit) * fade_in(t, 0.002f) * fade_out(t, 0.9f);
}
