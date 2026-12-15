/*
 * voice_traveler_freed.[ch] - SOUND_TRAVELER_FREED: a frozen traveler breaks free: ice shattering and a warm lantern 'glow' chord
 */
#include "sound/voice_traveler_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_traveler_freed(Chip *chip, float t)
{
    const float shatter = noise(chip, 0, 7500.0f) * 0.5f * expf(-t / 0.06f);
    const float glow = (sinf(TAU * 392.0f * t) * 0.3f + sinf(TAU * 494.0f * t) * 0.22f + sinf(TAU * 587.0f * t) * 0.18f) * fade_in(t, 0.05f) * fade_out(t, 0.75f);
    return shatter + glow;
}
