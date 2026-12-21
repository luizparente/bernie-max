/*
 * voice_harpoon_throw.[ch] - SOUND_HARPOON_THROW: the harpoon leaves his hand: a hard whoosh and a low thwip as the tether pays out
 */
#include "sound/voice_harpoon_throw.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_harpoon_throw(Chip *chip, float t)
{
    const float whoosh = noise(chip, 0, 2600.0f + 3200.0f * t) * 0.3f * fade_out(t, 0.3f) * fade_in(t, 0.01f);
    const float thwip = sinf(TAU * (260.0f - 150.0f * t) * t) * 0.32f * expf(-t * 18.0f);
    const float tether = pulse_at(95.0f, t, 0.5f) * 0.05f * fade_out(t, 0.3f);
    return whoosh + thwip + tether;
}
