/*
 * voice_walrus_crack.[ch] - SOUND_WALRUS_CRACK: a crack races across the ice from the slam: a zip of splitting that runs away
 */
#include "sound/voice_walrus_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_walrus_crack(Chip *chip, float t)
{
    const float zip = noise(chip, 0, 7000.0f - 5200.0f * t) * 0.3f * fade_out(t, 0.5f) * fade_in(t, 0.01f) * (0.55f + 0.45f * pulse_at(46.0f, t, 0.3f));
    const float groan = sinf(TAU * (240.0f - 120.0f * t) * t) * 0.1f * fade_out(t, 0.5f);
    return zip + groan;
}
