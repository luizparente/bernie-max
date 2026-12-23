/*
 * voice_halls_coin.[ch] - SOUND_HALLS_COIN: a silver crystal coin: two quick glassy notes
 */
#include "sound/voice_halls_coin.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_coin(Chip *chip, float t)
{
    (void)chip;
    const float one = t < 0.07f ? sinf(TAU * 1760.0f * t) * 0.3f : 0.0f;
    const float two = t < 0.07f ? 0.0f : sinf(TAU * 2637.0f * (t - 0.07f)) * 0.3f * expf(-(t - 0.07f) / 0.08f);
    return (one + two) * fade_out(t, 0.28f);
}
