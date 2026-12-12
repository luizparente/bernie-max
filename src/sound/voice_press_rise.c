/*
 * voice_press_rise.[ch] - SOUND_PRESS_RISE: the plate rises: a hydraulic hiss and a rattle of chain.
 */
#include "sound/voice_press_rise.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_press_rise(Chip *chip, float t)
{
    const float chain = sinf(TAU * 22.0f * t) > 0.85f ? noise(chip, 1, 9000.0f) * 0.4f : 0.0f;
    return (noise(chip, 0, 3500.0f) * 0.25f + chain) * fade_in(t, 0.05f) * fade_out(t, 0.55f);
}
