/*
 * voice_shield_raise.[ch] - SOUND_SHIELD_RAISE: he raises the shield: a short wooden creak and a dull thud
 */
#include "sound/voice_shield_raise.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_shield_raise(Chip *chip, float t)
{
    return sine(chip, 0, 190.0f - 70.0f * t / 0.16f) * 0.5f * expf(-t / 0.07f) + noise(chip, 0, 1800.0f) * 0.15f * expf(-t / 0.04f) + pulse(chip, 1, 310.0f, 0.2f) * 0.08f * fade_out(t, 0.08f);
}
