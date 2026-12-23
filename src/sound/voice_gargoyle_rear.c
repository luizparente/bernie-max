/*
 * voice_gargoyle_rear.[ch] - SOUND_GARGOYLE_REAR: the Chime Gargoyle rears: a low bell tone that swells under grinding stone
 */
#include "sound/voice_gargoyle_rear.h"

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

float voice_gargoyle_rear(Chip *chip, float t)
{
    const float stone = noise(chip, 0, 320.0f) * 0.2f * fade_out(t, 0.45f);
    const float tone = (sinf(TAU * 98.0f * t) * 0.4f + sinf(TAU * 147.3f * t) * 0.2f + bell(196.0f, t, 0.9f) * 0.3f) * fade_in(t, 0.5f);
    return (stone + tone) * fade_out(t, 0.7f);
}
