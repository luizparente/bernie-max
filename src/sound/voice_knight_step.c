/*
 * voice_knight_step.[ch] - SOUND_KNIGHT_STEP: an ice knight takes a step: a heavy thud of the greaves and a clink of plate
 */
#include "sound/voice_knight_step.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_knight_step(Chip *chip, float t)
{
    const float thud = sinf(TAU * 92.0f * t) * 0.7f * expf(-t / 0.07f);
    const float plate = (sinf(TAU * 540.0f * t) * 0.35f + sinf(TAU * 810.0f * t) * 0.25f) * expf(-t / 0.05f);
    return thud + plate + noise(chip, 0, 1800.0f) * 0.2f * expf(-t / 0.03f);
}
