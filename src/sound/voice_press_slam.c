/*
 * voice_press_slam.[ch] - SOUND_PRESS_SLAM: the plate hits the floor: a huge iron 'KRONK' with a bell-ring of metal.
 */
#include "sound/voice_press_slam.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_press_slam(Chip *chip, float t)
{
    return sinf(TAU * (42.0f + 95.0f * expf(-8.0f * t)) * t) * expf(-t / 0.22f) * 0.9f + noise(chip, 0, 4000.0f) * expf(-t / 0.05f) * 0.6f + sinf(TAU * 620.0f * t) * expf(-t / 0.12f) * 0.25f;
}
