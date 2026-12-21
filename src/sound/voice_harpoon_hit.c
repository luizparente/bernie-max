/*
 * voice_harpoon_hit.[ch] - SOUND_HARPOON_HIT: the harpoon strikes a creature: a heavy wet thwack and a ring of steel
 */
#include "sound/voice_harpoon_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_harpoon_hit(Chip *chip, float t)
{
    const float thwack = (noise(chip, 0, 1500.0f) * 0.3f + sinf(TAU * 150.0f * t) * 0.3f) * expf(-t * 34.0f);
    const float steel = sinf(TAU * 1900.0f * t) * 0.1f * expf(-t * 16.0f) * fade_in(t, 0.002f);
    return thwack + steel;
}
