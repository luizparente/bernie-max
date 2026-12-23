/*
 * voice_toad_gurgle.[ch] - SOUND_TOAD_GURGLE: a Geyser Toad's throat swells: a deep wet gurgle that climbs.
 */
#include "sound/voice_toad_gurgle.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_toad_gurgle(Chip *chip, float t)
{
    const float u = t / 0.7f;
    const float f = 70.0f + 90.0f * u + 40.0f * sinf(TAU * (9.0f + 10.0f * u) * t);
    const float croak = sine(chip, 0, f) * 0.55f + pulse(chip, 1, f * 2.0f, 0.3f) * 0.14f;
    const float plop = sinf(TAU * (300.0f + 900.0f * fmodf(t, 0.11f)) * t) * 0.2f * expf(-fmodf(t, 0.11f) / 0.025f);
    return (croak * (0.45f + 0.55f * u) + plop) * fade_in(t, 0.03f) * fade_out(t, 0.7f);
}
