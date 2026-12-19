/*
 * voice_parrot_squawk.[ch] - SOUND_PARROT_SQUAWK: a ghost parrot squawks its warning: a hollow, wavering screech with an eerie echo behind it
 */
#include "sound/voice_parrot_squawk.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_parrot_squawk(Chip *chip, float t)
{
    const float bend = 1500.0f + 700.0f * sinf(TAU * 9.0f * t) + 600.0f * t;
    const float voice = pulse(chip, 0, bend, 0.35f) * 0.3f + saw(chip, 1, bend * 0.5f) * 0.18f;
    const float hollow = sinf(TAU * 330.0f * t) * 0.12f;
    const float echo = t > 0.2f ? noise(chip, 0, 2400.0f) * 0.1f * fade_out(t, 0.55f) : 0.0f;
    return (voice + hollow) * fade_in(t, 0.02f) * fade_out(t, 0.55f) + echo;
}
