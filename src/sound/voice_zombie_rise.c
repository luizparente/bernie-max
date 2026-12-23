/*
 * voice_zombie_rise.[ch] - SOUND_ZOMBIE_RISE: the earth breaks and something low groans up out of it
 */
#include "sound/voice_zombie_rise.h"

#include <math.h>

#include "core/mathutil.h"

float voice_zombie_rise(Chip *chip, float t)
{
    const float crumble = noise(chip, 0, 900.0f + 600.0f * sinf(TAU * 7.0f * t)) * 0.55f * fade_out(t, 0.6f);
    const float groan = saw(chip, 0, 66.0f + 50.0f * clampf(t / 0.7f, 0.0f, 1.0f)) * 0.4f * fade_in(t, 0.2f) * fade_out(t, 0.75f);
    return (crumble + groan) * fade_in(t, 0.01f);
}
