/*
 * voice_slide_hop.[ch] - SOUND_SLIDE_HOP: he hops the sledge: a quick rising 'whup' and a puff of snow
 */
#include "sound/voice_slide_hop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_hop(Chip *chip, float t)
{
    return sinf(TAU * (220.0f + 2800.0f * t) * t) * expf(-t / 0.09f) * 0.55f + noise(chip, 0, 3000.0f) * 0.25f * fade_in(t, 0.01f) * fade_out(t, 0.18f);
}
