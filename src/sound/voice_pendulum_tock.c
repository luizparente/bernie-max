/*
 * voice_pendulum_tock.[ch] - SOUND_PENDULUM_TOCK: a great pendulum passes the bottom of its swing: a deep wooden tock
 */
#include "sound/voice_pendulum_tock.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_pendulum_tock(Chip *chip, float t)
{
    return (sinf(TAU * 210.0f * t) * 0.42f + noise(chip, 0, 1800.0f) * 0.16f * expf(-t / 0.006f)) * expf(-t / 0.04f) * fade_in(t, 0.001f) * fade_out(t, 0.16f);
}
