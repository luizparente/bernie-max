/*
 * voice_swordsman_step.[ch] - SOUND_SWORDSMAN_STEP: a Bone Swordsman's step: a clank of rusted armour scraps
 */
#include "sound/voice_swordsman_step.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_swordsman_step(Chip *chip, float t)
{
    return sinf(TAU * 1350.0f * t) * expf(-t / 0.03f) * 0.4f + sinf(TAU * 2050.0f * t) * expf(-t / 0.02f) * 0.25f + noise(chip, 0, 5000.0f) * 0.3f * expf(-t / 0.015f);
}
