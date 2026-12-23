/*
 * voice_drip_shatter.[ch] - SOUND_DRIP_SHATTER: the icicle bursts on the wet rock: a bright splintering and a splash.
 */
#include "sound/voice_drip_shatter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_drip_shatter(Chip *chip, float t)
{
    const float glass = (sinf(TAU * 2350.0f * t) * 0.22f + sinf(TAU * 3380.0f * t) * 0.16f + sinf(TAU * 4410.0f * t) * 0.1f) * expf(-t / 0.05f);
    const float splinter = noise(chip, 0, 9000.0f) * 0.34f * expf(-t / 0.03f);
    const float wet = noise(chip, 1, 1600.0f) * 0.25f * fade_in(t, 0.03f) * expf(-t / 0.09f);
    return (glass + splinter + wet) * fade_in(t, 0.001f) * fade_out(t, 0.34f);
}
