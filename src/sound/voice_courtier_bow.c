/*
 * voice_courtier_bow.[ch] - SOUND_COURTIER_BOW: a courtier bows: a little porcelain creak and a polite two-note chink
 */
#include "sound/voice_courtier_bow.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_courtier_bow(Chip *chip, float t)
{
    const float creak = sinf(TAU * (190.0f - 60.0f * t) * t) * (0.5f + 0.5f * pulse_at(31.0f, t, 0.4f)) * 0.14f * fade_out(t, 0.3f);
    const float one = sinf(TAU * 1568.0f * t) * 0.2f * expf(-t / 0.09f);
    const float two = t < 0.22f ? 0.0f : sinf(TAU * 1175.0f * (t - 0.22f)) * 0.2f * expf(-(t - 0.22f) / 0.1f);
    return creak + one + two + noise(chip, 0, 3000.0f) * 0.02f * fade_out(t, 0.2f);
}
