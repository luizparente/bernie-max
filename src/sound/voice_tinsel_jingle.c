/*
 * voice_tinsel_jingle.[ch] - SOUND_TINSEL_JINGLE: he brushes the tangled tinsel: a shimmering shiver of tiny high bells.
 */
#include "sound/voice_tinsel_jingle.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_tinsel_jingle(Chip *chip, float t)
{
    const float shimmer = (sinf(TAU * 3200.0f * t) + sinf(TAU * 4100.0f * t) * 0.8f + sinf(TAU * 5300.0f * t) * 0.6f) * 0.12f * (0.5f + 0.5f * sinf(TAU * 23.0f * t));
    const float foil = noise(chip, 0, 7000.0f) * 0.12f * expf(-t / 0.2f);
    return (shimmer * expf(-t / 0.22f) + foil) * fade_in(t, 0.01f) * fade_out(t, 0.5f);
}
