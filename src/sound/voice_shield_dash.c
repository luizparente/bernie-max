/*
 * voice_shield_dash.[ch] - SOUND_SHIELD_DASH: the shield dash: a rushing whoosh with a heavy wooden thump behind it
 */
#include "sound/voice_shield_dash.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_shield_dash(Chip *chip, float t)
{
    const float rush = noise(chip, 0, 3400.0f - 2200.0f * t / 0.3f) * 0.45f * fade_in(t, 0.03f) * fade_out(t, 0.3f);
    const float thump = sinf(TAU * (110.0f - 40.0f * t) * t) * 0.6f * expf(-t / 0.08f);
    return rush + thump;
}
