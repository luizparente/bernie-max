/*
 * voice_halls_bridge.[ch] - SOUND_HALLS_BRIDGE: a bridge of light forms: a humming swell with sparkles climbing over it
 */
#include "sound/voice_halls_bridge.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_bridge(Chip *chip, float t)
{
    const float hum = (sinf(TAU * 330.0f * t) + sinf(TAU * 495.0f * t)) * 0.14f * fade_in(t, 0.3f) * fade_out(t, 0.9f);
    const float spark = sinf(TAU * (1500.0f + 2200.0f * t) * t) * 0.09f * pulse_at(14.0f, t, 0.35f) * fade_out(t, 0.9f);
    return hum + spark + noise(chip, 0, 9000.0f) * 0.03f * fade_in(t, 0.4f) * fade_out(t, 0.9f);
}
