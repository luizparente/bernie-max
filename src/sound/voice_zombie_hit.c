/*
 * voice_zombie_hit.[ch] - SOUND_ZOMBIE_HIT: a wet squelch and it is sent flying
 */
#include "sound/voice_zombie_hit.h"

#include "core/mathutil.h"

float voice_zombie_hit(Chip *chip, float t)
{
    const float squelch = noise(chip, 0, 2400.0f) * 0.5f * fade_out(t, 0.12f);
    const float drop = sine(chip, 0, 320.0f - 240.0f * clampf(t / 0.3f, 0.0f, 1.0f)) * 0.7f * fade_out(t, 0.35f);
    return squelch + drop;
}
