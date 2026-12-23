/*
 * voice_bun_coin.[ch] - SOUND_BUN_COIN: a steamed bun coin: a soft warm 'pop' and a little two-note ting.
 */
#include "sound/voice_bun_coin.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bun_coin(Chip *chip, float t)
{
    const float pop = sinf(TAU * (260.0f + 600.0f * t) * t) * 0.3f * expf(-t / 0.025f);
    const float f = t < 0.06f ? 1109.0f : 1480.0f;
    const float ting = (sine(chip, 0, f) * 0.42f + sine(chip, 1, f * 2.0f) * 0.1f) * fade_in(t, 0.004f) * fade_out(t, 0.22f);
    return (pop + ting) * fade_in(t, 0.001f) * fade_out(t, 0.22f);
}
