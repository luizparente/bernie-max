/*
 * voice_tank_clang.[ch] - SOUND_TANK_CLANG: a blow bounces off the tank's armour: a dull, heavy 'dang' of iron that does nothing.
 */
#include "sound/voice_tank_clang.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_tank_clang(Chip *chip, float t)
{
    const float dang = (sinf(TAU * 240.0f * t) + 0.8f * sinf(TAU * 365.0f * t) + 0.4f * sinf(TAU * 690.0f * t)) * expf(-t / 0.12f);
    return dang * fade_in(t, 0.001f) * 0.4f + noise(chip, 0, (float)SYNTH_RATE / 3.0f) * expf(-t / 0.008f) * 0.4f;
}
