/*
 * voice_tank_crash.[ch] - SOUND_TANK_CRASH: the tank crashes into the end of the arena: a huge iron 'KRANG' with a long, ringing rumble.
 */
#include "sound/voice_tank_crash.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_tank_crash(Chip *chip, float t)
{
    chip->smooth += 0.06f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float boom = sinf(TAU * (70.0f - 35.0f * minf(t / 0.3f, 1.0f)) * t) * fade_in(t, 0.002f) * expf(-t / 0.25f);
    const float iron = (sinf(TAU * 310.0f * t) + 0.7f * sinf(TAU * 483.0f * t) + 0.5f * sinf(TAU * 871.0f * t)) * expf(-t / 0.22f) * 0.22f;
    return boom + iron + chip->smooth * 1.4f * expf(-t / 0.35f);
}
