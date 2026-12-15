/*
 * voice_snowball_roll.[ch] - SOUND_SNOWBALL_ROLL: a giant snowball rolls in: a heavy crunching roll with a deep thud under it
 */
#include "sound/voice_snowball_roll.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snowball_roll(Chip *chip, float t)
{
    const float beat = 0.5f + 0.5f * sinf(TAU * 8.0f * t);
    return (noise(chip, 0, 900.0f) * 0.5f * beat + sinf(TAU * 64.0f * t) * 0.4f + noise(chip, 1, 4000.0f) * 0.12f * beat) * fade_in(t, 0.08f) * fade_out(t, 0.9f);
}
