/*
 * voice_jumper_rattle.[ch] - SOUND_JUMPER_RATTLE: a jack-in-the-box shakes before it bursts: a wooden rattle that quickens.
 */
#include "sound/voice_jumper_rattle.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_jumper_rattle(Chip *chip, float t)
{
    const float u = t / 0.5f;
    return (noise(chip, 0, 200.0f + 600.0f * u) * 0.5f * (0.5f + 0.5f * sinf(TAU * (22.0f + 20.0f * u) * t)) + sinf(TAU * 220.0f * t) * 0.1f) * fade_in(t, 0.03f) * fade_out(t, 0.5f);
}
