/*
 * voice_scuttler_hit.[ch] - SOUND_SCUTTLER_HIT: a scuttler is struck: a clank on its iron shell and the crunch of a crab flung away
 */
#include "sound/voice_scuttler_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_scuttler_hit(Chip *chip, float t)
{
    const float clank = (sinf(TAU * 640.0f * t) * 0.5f + sinf(TAU * 1710.0f * t) * 0.25f) * expf(-t / 0.09f);
    const float crunch = t > 0.04f ? noise(chip, 0, 2600.0f) * 0.45f * expf(-(t - 0.04f) / 0.05f) : 0.0f;
    return clank + crunch;
}
