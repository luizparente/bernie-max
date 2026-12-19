/*
 * voice_cart_clatter.[ch] - SOUND_CART_CLATTER: the minecart's wheels cross a rail joint: a double knock.
 */
#include "sound/voice_cart_clatter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cart_clatter(Chip *chip, float t)
{
    const float second = t > 0.06f ? t - 0.06f : 0.0f;
    return (noise(chip, 0, 3000.0f) * expf(-t / 0.015f) * 0.45f + sinf(TAU * 220.0f * t) * expf(-t / 0.05f) * 0.3f) + (t > 0.06f ? sinf(TAU * 190.0f * second) * expf(-second / 0.04f) * 0.3f : 0.0f);
}
