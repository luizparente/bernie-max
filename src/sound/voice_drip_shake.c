/*
 * voice_drip_shake.[ch] - SOUND_DRIP_SHAKE: a snowmelt icicle loosens: a thin creak and two drips.
 */
#include "sound/voice_drip_shake.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_drip_shake(Chip *chip, float t)
{
    const float creak = pulse_at(95.0f + 260.0f * t, t, 0.1f) * 0.22f * fade_out(t, 0.2f);
    const float a = t > 0.1f ? sinf(TAU * (1500.0f + 4000.0f * (t - 0.1f)) * t) * 0.45f * expf(-(t - 0.1f) / 0.02f) : 0.0f;
    const float b = t > 0.23f ? sinf(TAU * (1900.0f + 4000.0f * (t - 0.23f)) * t) * 0.35f * expf(-(t - 0.23f) / 0.02f) : 0.0f;
    return (creak + a + b + noise(chip, 0, 5000.0f) * 0.04f) * fade_in(t, 0.004f) * fade_out(t, 0.36f);
}
