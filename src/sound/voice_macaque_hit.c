/*
 * voice_macaque_hit.[ch] - SOUND_MACAQUE_HIT: a macaque is struck: a shrill screech that shoots up and cracks.
 */
#include "sound/voice_macaque_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_macaque_hit(Chip *chip, float t)
{
    const float f = (t < 0.1f ? 900.0f + 6000.0f * t : 1500.0f - 2400.0f * (t - 0.1f)) * (1.0f + 0.06f * sinf(TAU * 38.0f * t));
    const float screech = pulse(chip, 0, f, 0.25f) * 0.42f + saw(chip, 1, f * 1.5f) * 0.18f;
    const float rasp = noise(chip, 0, 6000.0f) * 0.14f * expf(-t / 0.1f);
    return (screech + rasp) * fade_in(t, 0.004f) * fade_out(t, 0.4f);
}
