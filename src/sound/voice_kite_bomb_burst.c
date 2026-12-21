/*
 * voice_kite_bomb_burst.[ch] - SOUND_KITE_BOMB_BURST: a snowball bomb bursts: a soft poof, a low thump and a long fine hiss of snow
 */
#include "sound/voice_kite_bomb_burst.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_kite_bomb_burst(Chip *chip, float t)
{
    const float poof = noise(chip, 0, 1000.0f) * 0.5f * expf(-t / 0.1f);
    const float thump = sinf(TAU * (120.0f - 50.0f * t) * t) * 0.6f * expf(-t / 0.08f);
    const float hiss = noise(chip, 1, 6500.0f) * 0.16f * fade_out(t, 0.45f);
    return poof + thump + hiss;
}
