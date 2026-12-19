/*
 * voice_list_shift.[ch] - SOUND_LIST_SHIFT: the ice shifts under the hull and the deck lurches: a deep thud, a grinding slide and a sharp crack of ice
 */
#include "sound/voice_list_shift.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_list_shift(Chip *chip, float t)
{
    const float thud = sinf(TAU * (62.0f - 30.0f * minf(t, 0.3f)) * t) * expf(-t / 0.2f);
    const float grind = noise(chip, 0, 600.0f) * 0.4f * fade_in(t, 0.05f) * fade_out(t, 0.7f);
    const float crack = t > 0.05f ? noise(chip, 1, 9000.0f) * 0.55f * expf(-(t - 0.05f) / 0.025f) : 0.0f;
    return thud * 0.9f + grind + crack;
}
