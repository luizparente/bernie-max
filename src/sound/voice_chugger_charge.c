/*
 * voice_chugger_charge.[ch] - SOUND_CHUGGER_CHARGE: the locomotive sets off: chuffs that run faster and a rising engine rumble.
 */
#include "sound/voice_chugger_charge.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_chugger_charge(Chip *chip, float t)
{
    const float u = t / 0.6f;
    const float chuff = sinf(TAU * (8.0f + 14.0f * u) * t) > 0.0f ? noise(chip, 0, 3000.0f) * 0.5f : 0.0f;
    return (chuff + saw(chip, 0, 70.0f + 90.0f * u) * 0.35f) * fade_in(t, 0.02f) * fade_out(t, 0.6f);
}
