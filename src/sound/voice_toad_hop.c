/*
 * voice_toad_hop.[ch] - SOUND_TOAD_HOP: the toad heaves itself out of its pool: a rubbery rising croak and water sliding off.
 */
#include "sound/voice_toad_hop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_toad_hop(Chip *chip, float t)
{
    const float f = 110.0f + 700.0f * t * t * 3.0f;
    const float boing = (sine(chip, 0, f) * 0.45f + saw(chip, 1, f * 0.5f) * 0.2f) * fade_out(t, 0.3f);
    const float water = noise(chip, 0, 1800.0f) * 0.2f * expf(-t / 0.08f);
    return (boing + water) * fade_in(t, 0.008f) * fade_out(t, 0.3f);
}
