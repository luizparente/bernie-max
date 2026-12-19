/*
 * voice_rock_land.[ch] - SOUND_ROCK_LAND: a rock hits the floor and breaks: a crash of stone.
 */
#include "sound/voice_rock_land.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_rock_land(Chip *chip, float t)
{
    return noise(chip, 0, 1800.0f) * expf(-t / 0.12f) * 0.7f + sinf(TAU * 70.0f * t) * expf(-t / 0.1f) * 0.5f;
}
