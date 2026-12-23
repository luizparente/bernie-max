/*
 * voice_mirror_wide.[ch] - SOUND_MIRROR_WIDE: the charged mirror: a wide blaze of light, a chord that swells and shimmers
 */
#include "sound/voice_mirror_wide.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_mirror_wide(Chip *chip, float t)
{
    const float chord = (sinf(TAU * 587.0f * t) + sinf(TAU * 880.0f * t) + sinf(TAU * 1175.0f * t) + sinf(TAU * 1480.0f * t)) * 0.1f;
    const float shimmer = 0.7f + 0.3f * sinf(TAU * 22.0f * t);
    const float rush = noise(chip, 0, 8000.0f) * 0.18f * expf(-t / 0.2f);
    return (chord * shimmer + rush) * fade_in(t, 0.02f) * fade_out(t, 0.7f);
}
