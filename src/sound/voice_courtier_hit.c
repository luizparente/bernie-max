/*
 * voice_courtier_hit.[ch] - SOUND_COURTIER_HIT: a courtier is struck: porcelain cracking and a startled "oh"
 */
#include "sound/voice_courtier_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_courtier_hit(Chip *chip, float t)
{
    const float crack = noise(chip, 0, 8200.0f) * 0.4f * expf(-t / 0.03f);
    const float oh = pulse(chip, 0, stepped(t) < 0.08f ? 660.0f : 494.0f, 0.3f) * 0.16f * fade_out(t, 0.3f);
    const float chips = sinf(TAU * 2793.0f * t) * 0.12f * expf(-t / 0.08f);
    return crack + oh + chips;
}
