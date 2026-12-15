/*
 * voice_archer_fire.[ch] - SOUND_ARCHER_FIRE: a Bone Archer looses its arrow: the twang of the string and a quick hiss
 */
#include "sound/voice_archer_fire.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_archer_fire(Chip *chip, float t)
{
    return sinf(TAU * (310.0f - 90.0f * t) * t) * expf(-t / 0.08f) * 0.6f + noise(chip, 0, 3500.0f) * 0.3f * expf(-t / 0.035f);
}
