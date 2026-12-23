/*
 * voice_prism_hit.[ch] - SOUND_PRISM_HIT: a prism sprite is struck: crystal shards scattering and a squeak
 */
#include "sound/voice_prism_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_prism_hit(Chip *chip, float t)
{
    const float burst = noise(chip, 0, 9500.0f) * 0.34f * expf(-t / 0.04f);
    const float squeak = sinf(TAU * (1800.0f - 2400.0f * t) * t) * 0.2f * fade_out(t, 0.22f);
    const float bits = (sinf(TAU * 4200.0f * t) + sinf(TAU * 5300.0f * t)) * 0.07f * pulse_at(19.0f, t, 0.3f) * fade_out(t, 0.32f);
    return burst + squeak + bits;
}
