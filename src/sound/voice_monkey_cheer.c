/*
 * voice_monkey_cheer.[ch] - SOUND_MONKEY_CHEER: a freed baby monkey hops for joy: one tiny bright 'eep!'.
 */
#include "sound/voice_monkey_cheer.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_monkey_cheer(Chip *chip, float t)
{
    const float f = 900.0f + 3200.0f * t + 40.0f * sinf(TAU * 26.0f * t);
    return (sine(chip, 0, f) * 0.5f + sine(chip, 1, f * 2.0f) * 0.16f) * fade_in(t, 0.012f) * fade_out(t, 0.22f);
}
