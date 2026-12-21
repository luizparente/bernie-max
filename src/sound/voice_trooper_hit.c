/*
 * voice_trooper_hit.[ch] - SOUND_TROOPER_HIT: the trooper is struck: a cartoon squawk and the clang of the tin helmet
 */
#include "sound/voice_trooper_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_trooper_hit(Chip *chip, float t)
{
    (void)chip;
    const float squawk = pulse_at(380.0f - 160.0f * t, t, 0.35f) * 0.2f * expf(-t * 9.0f);
    const float clang = (sinf(TAU * 1500.0f * t) + sinf(TAU * 2270.0f * t) * 0.6f) * 0.12f * expf(-t * 22.0f) * fade_in(t, 0.002f);
    return squawk + clang;
}
