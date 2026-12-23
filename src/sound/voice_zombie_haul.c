/*
 * voice_zombie_haul.[ch] - SOUND_ZOMBIE_HAUL: a hand drags it on over the grit
 */
#include "sound/voice_zombie_haul.h"

#include "core/mathutil.h"

float voice_zombie_haul(Chip *chip, float t)
{
    return noise(chip, 0, 1500.0f - 900.0f * clampf(t / 0.22f, 0.0f, 1.0f)) * 0.9f * fade_in(t, 0.03f) * fade_out(t, 0.22f);
}
