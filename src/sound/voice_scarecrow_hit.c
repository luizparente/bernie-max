/*
 * voice_scarecrow_hit.[ch] - SOUND_SCARECROW_HIT: a scarecrow is struck: a burst of dry straw and a limp wooden clatter
 */
#include "sound/voice_scarecrow_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_scarecrow_hit(Chip *chip, float t)
{
    const float burst = noise(chip, 0, 6200.0f) * 0.6f * expf(-t / 0.07f);
    const float clatter = t > 0.05f ? sinf(TAU * 330.0f * t) * 0.3f * expf(-(t - 0.05f) / 0.05f) * (0.5f + 0.5f * sinf(TAU * 31.0f * t)) : 0.0f;
    return burst + clatter + noise(chip, 1, 2400.0f) * 0.2f * fade_out(t, 0.4f);
}
