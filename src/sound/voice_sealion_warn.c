/*
 * voice_sealion_warn.[ch] - SOUND_SEALION_WARN: the ice bulges over a lurking sealion: a long, rising, groaning creak.
 */
#include "sound/voice_sealion_warn.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sealion_warn(Chip *chip, float t)
{
    const float rise = fminf(t / 0.85f, 1.0f);
    const float creak = pulse(chip, 0, 90.0f + 160.0f * rise * rise + 25.0f * sinf(TAU * (9.0f + 14.0f * rise) * t), 0.15f);
    const float stress = noise(chip, 0, 220.0f + 1200.0f * rise) * 0.35f * (0.3f + rise);
    return (creak * 0.45f + stress + sinf(TAU * 48.0f * t) * 0.3f) * fade_in(t, 0.12f) * fade_out(t, 0.1f) * (0.4f + 0.6f * rise);
}
