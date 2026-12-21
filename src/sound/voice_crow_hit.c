/*
 * voice_crow_hit.[ch] - SOUND_CROW_HIT: a crow is struck: a startled squawk and a flutter of black feathers
 */
#include "sound/voice_crow_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_crow_hit(Chip *chip, float t)
{
    const float squawk = (pulse(chip, 0, 880.0f - 400.0f * t, 0.3f) * 0.3f) * fade_out(t, 0.22f);
    return squawk + noise(chip, 0, 2200.0f) * 0.35f * fade_out(t, 0.35f) * (0.6f + 0.4f * sinf(TAU * 30.0f * t));
}
