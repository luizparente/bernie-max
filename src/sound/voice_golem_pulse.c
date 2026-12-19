/*
 * voice_golem_pulse.[ch] - SOUND_GOLEM_PULSE: a Golem's cracks begin to glow: a low rising hum with a crackle, the warning of the slam.
 */
#include "sound/voice_golem_pulse.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_golem_pulse(Chip *chip, float t)
{
    const float swell = sinf((TAU / 2.0f) * t / 0.7f);
    return (sinf(TAU * (90.0f + 70.0f * t) * t) + 0.5f * sinf(TAU * (180.0f + 140.0f * t) * t)) * swell * 0.4f + noise(chip, 0, 400.0f) * swell * 0.15f;
}
