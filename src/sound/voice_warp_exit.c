/*
 * voice_warp_exit.[ch] - SOUND_WARP_EXIT: he pops out of the other pipe: a cork 'pop' and a bright rising run with a bell tick.
 */
#include "sound/voice_warp_exit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_warp_exit(Chip *chip, float t)
{
    const float pop = noise(chip, 0, 2600.0f) * expf(-t / 0.025f) * 0.6f + sinf(TAU * 220.0f * t) * expf(-t / 0.05f) * 0.5f;
    const float u = fminf(t / 0.35f, 1.0f);
    const float run = t > 0.05f ? sinf(TAU * (260.0f + 900.0f * u * u) * t) * 0.3f * expf(-(t - 0.05f) / 0.3f) : 0.0f;
    const float bell = t > 0.3f ? sinf(TAU * 1760.0f * (t - 0.3f)) * expf(-(t - 0.3f) / 0.12f) * 0.3f : 0.0f;
    return (pop + run + bell) * fade_in(t, 0.004f) * fade_out(t, 0.6f);
}
