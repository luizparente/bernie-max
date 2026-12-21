/*
 * voice_trooper_lean.[ch] - SOUND_TROOPER_LEAN: a Frost Penguin Trooper leans forward to charge: the dented tin helmet rattles and a squeak rises
 */
#include "sound/voice_trooper_lean.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_trooper_lean(Chip *chip, float t)
{
    const float rattle = pulse_at(26.0f, t, 0.22f) * 0.14f * (0.6f + 0.4f * sinf(TAU * 9.0f * t)) * fade_in(t, 0.01f);
    const float tin = noise(chip, 0, 3800.0f) * 0.1f * (0.5f + 0.5f * pulse_at(26.0f, t, 0.3f));
    const float squeak = sinf(TAU * (520.0f + 520.0f * t) * t) * 0.12f * fade_in(t, 0.1f) * fade_out(t, 0.12f);
    return (rattle + tin + squeak) * fade_out(t, 0.1f);
}
