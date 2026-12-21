/*
 * voice_knight_charge.[ch] - SOUND_KNIGHT_CHARGE: an ice knight charges: a deep roar of the rush with an armoured gallop under it
 */
#include "sound/voice_knight_charge.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_knight_charge(Chip *chip, float t)
{
    const float gallop = 0.5f + 0.5f * sinf(TAU * 8.0f * t - 1.2f);
    const float roar = saw(chip, 0, 64.0f + 46.0f * t / 0.9f) * 0.4f + pulse(chip, 1, 96.0f + 60.0f * t / 0.9f, 0.4f) * 0.2f;
    return (roar * (0.55f + 0.45f * gallop) + noise(chip, 0, 2200.0f) * 0.22f * gallop) * fade_in(t, 0.08f) * fade_out(t, 0.9f);
}
