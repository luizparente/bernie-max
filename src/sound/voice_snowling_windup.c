/*
 * voice_snowling_windup.[ch] - SOUND_SNOWLING_WINDUP: a snowling draws its wooden spoon back: a rising creak of dry wood
 */
#include "sound/voice_snowling_windup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snowling_windup(Chip *chip, float t)
{
    const float bend = sine(chip, 0, 300.0f + 220.0f * t / 0.35f + 18.0f * sinf(TAU * 24.0f * t));
    return (bend * 0.35f + pulse(chip, 1, 410.0f + 150.0f * t, 0.2f) * 0.12f + noise(chip, 0, 2400.0f) * 0.12f) * fade_in(t, 0.04f) * fade_out(t, 0.35f);
}
