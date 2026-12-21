/*
 * voice_shield_glance.[ch] - SOUND_SHIELD_GLANCE: a projectile glances off the shield: a bright metallic ting with a spark of crackle
 */
#include "sound/voice_shield_glance.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_shield_glance(Chip *chip, float t)
{
    const float ting = (sinf(TAU * 2350.0f * t) * 0.4f + sinf(TAU * 3700.0f * t) * 0.25f + sinf(TAU * 1250.0f * t) * 0.2f) * expf(-t / 0.1f);
    return ting + noise(chip, 0, 7000.0f) * 0.3f * expf(-t / 0.02f);
}
