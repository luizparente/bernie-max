/*
 * voice_scuttler_tuck.[ch] - SOUND_SCUTTLER_TUCK: the scuttler tucks its legs into its cannonball shell: a fast stuttering rattle of iron
 */
#include "sound/voice_scuttler_tuck.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_scuttler_tuck(Chip *chip, float t)
{
    const float rattle = 0.5f + 0.5f * sinf(TAU * 38.0f * t);
    const float ring = sinf(TAU * 920.0f * t) * 0.18f * expf(-t / 0.12f);
    return noise(chip, 0, 4200.0f) * 0.5f * rattle * fade_out(t, 0.34f) + ring;
}
