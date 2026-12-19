/*
 * voice_bow_thunk.[ch] - SOUND_BOW_THUNK: the arrow sticks in a wall: a dull thud and the shaft humming for a moment
 */
#include "sound/voice_bow_thunk.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bow_thunk(Chip *chip, float t)
{
    const float thud = (noise(chip, 0, 900.0f) * 0.3f + sinf(TAU * 95.0f * t) * 0.34f) * expf(-t * 30.0f);
    const float hum = sinf(TAU * 520.0f * t) * 0.14f * (0.7f + 0.3f * sinf(TAU * 38.0f * t)) * fade_out(t, 0.3f) * fade_in(t, 0.004f);
    return thud + hum;
}
