/*
 * voice_cannon_bounce.[ch] - SOUND_CANNON_BOUNCE: the disc ricochets off a wall: a springy 'bwing' with a glassy ping.
 */
#include "sound/voice_cannon_bounce.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cannon_bounce(Chip *chip, float t)
{
    const float bwing = sinf(TAU * (1500.0f - 900.0f * minf(t / 0.12f, 1.0f) + 80.0f * sinf(TAU * 40.0f * t)) * t) * fade_in(t, 0.002f) * expf(-t / 0.1f);
    return bwing * 0.8f + sinf(TAU * 3100.0f * t) * expf(-t / 0.03f) * 0.3f + noise(chip, 0, (float)SYNTH_RATE / 3.0f) * expf(-t / 0.005f) * 0.3f;
}
