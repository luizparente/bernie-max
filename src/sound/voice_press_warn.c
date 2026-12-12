/*
 * voice_press_warn.[ch] - SOUND_PRESS_WARN: a stamping press shudders before it slams: a low rattling buzz with metallic clinks.
 */
#include "sound/voice_press_warn.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_press_warn(Chip *chip, float t)
{
    const float buzz = pulse(chip, 0, 55.0f + 20.0f * sinf(TAU * 30.0f * t), 0.3f) * 0.4f;
    const float clink = sinf(TAU * 1700.0f * t) * (sinf(TAU * 16.0f * t) > 0.8f ? 0.4f : 0.0f);
    return (buzz + clink + noise(chip, 0, 500.0f) * 0.15f) * fade_in(t, 0.03f) * fade_out(t, 0.5f);
}
