/*
 * voice_kite_drop.[ch] - SOUND_KITE_DROP: a kite scout lets its snowball bomb go: a rustle of the pouch, a fuse hiss and a falling whistle
 */
#include "sound/voice_kite_drop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_kite_drop(Chip *chip, float t)
{
    const float rustle = noise(chip, 0, 2800.0f) * 0.3f * expf(-t / 0.05f);
    const float hiss = noise(chip, 1, 8000.0f) * 0.18f * fade_in(t, 0.03f) * fade_out(t, 0.3f);
    const float whistle = sine(chip, 0, 1500.0f - 900.0f * t / 0.3f) * 0.2f * fade_in(t, 0.05f) * fade_out(t, 0.3f);
    return rustle + hiss + whistle;
}
