/*
 * voice_swordsman_hit.[ch] - SOUND_SWORDSMAN_HIT: a Bone Swordsman is struck: armour crashing apart and a dull ring of the dropped blade
 */
#include "sound/voice_swordsman_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_swordsman_hit(Chip *chip, float t)
{
    return noise(chip, 0, 4500.0f) * 0.55f * expf(-t / 0.07f) + sinf(TAU * 1250.0f * t) * 0.3f * expf(-t / 0.13f) + sinf(TAU * 1870.0f * t) * 0.2f * expf(-t / 0.1f);
}
