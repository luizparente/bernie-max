/*
 * voice_tank_charge.[ch] - SOUND_TANK_CHARGE: the tank charges: a revving diesel rumble that climbs, with clanking tracks.
 */
#include "sound/voice_tank_charge.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_tank_charge(Chip *chip, float t)
{
    chip->smooth += 0.05f * (noise(chip, 0, (float)SYNTH_RATE / 3.0f) - chip->smooth);
    const float f = 52.0f + 60.0f * minf(t / 0.6f, 1.0f);
    const float engine = (sinf(TAU * f * t) + 0.6f * sinf(TAU * 2.0f * f * t + 1.0f) + 0.3f * sinf(TAU * 3.0f * f * t)) * 0.5f;
    const float clank = (sinf(TAU * 22.0f * t) > 0.8f ? 1.0f : 0.0f) * noise(chip, 1, (float)SYNTH_RATE / 8.0f) * 0.25f;
    return (engine * fade_in(t, 0.03f) * expf(-t / 0.55f) + chip->smooth * 0.8f * expf(-t / 0.5f) + clank);
}
