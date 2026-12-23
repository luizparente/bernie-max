/*
 * voice_mirror_hit.[ch] - SOUND_MIRROR_HIT: sunlight strikes a creature: a sizzling flare and a chink of glass
 */
#include "sound/voice_mirror_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_mirror_hit(Chip *chip, float t)
{
    const float sizzle = noise(chip, 0, 6500.0f) * 0.3f * expf(-t / 0.08f) * (0.5f + 0.5f * pulse_at(70.0f, t, 0.4f));
    return sizzle + sinf(TAU * 1397.0f * t) * 0.2f * expf(-t / 0.08f) + sinf(TAU * 2093.0f * t) * 0.12f * expf(-t / 0.1f);
}
