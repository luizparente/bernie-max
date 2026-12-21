/*
 * voice_seal_crack.[ch] - SOUND_SEAL_CRACK: the ice pocket round a seal pup cracks: a creak and a sharp snap, and a worried squeak
 */
#include "sound/voice_seal_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_seal_crack(Chip *chip, float t)
{
    const float creak = pulse_at(180.0f + 60.0f * t, t, 0.4f) * 0.1f * fade_out(t, 0.3f);
    const float snap = noise(chip, 0, 5200.0f) * 0.28f * expf(-(t - 0.18f) * 60.0f) * (t > 0.18f ? 1.0f : 0.0f);
    const float squeak = sinf(TAU * (900.0f + 300.0f * t) * t) * 0.08f * fade_out(t, 0.14f) * (t < 0.2f ? 1.0f : 0.0f);
    return creak + snap + squeak;
}
