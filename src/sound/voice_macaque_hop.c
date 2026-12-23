/*
 * voice_macaque_hop.[ch] - SOUND_MACAQUE_HOP: it gathers itself and hops: a cheeky two-note 'ee-ip!' that leaps up.
 */
#include "sound/voice_macaque_hop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_macaque_hop(Chip *chip, float t)
{
    const float f = (t < 0.09f ? 620.0f + 1800.0f * t : 940.0f + 2600.0f * (t - 0.09f)) + 40.0f * sinf(TAU * 30.0f * t);
    const float chirp = pulse(chip, 0, f, 0.35f) * 0.4f + sine(chip, 1, f * 2.0f) * 0.2f;
    const float gate = t < 0.08f ? 1.0f : (t < 0.1f ? 0.0f : 1.0f);
    return chirp * gate * fade_in(t, 0.006f) * fade_out(t, 0.24f);
}
