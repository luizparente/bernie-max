/*
 * voice_zombie_groan.[ch] - SOUND_ZOMBIE_GROAN: a slow, hollow "uuurgh"
 */
#include "sound/voice_zombie_groan.h"

#include <math.h>

#include "core/mathutil.h"

float voice_zombie_groan(Chip *chip, float t)
{
    const float f = 118.0f - 30.0f * clampf(t / 0.9f, 0.0f, 1.0f) + 7.0f * sinf(TAU * 6.0f * t);
    const float voice = pulse(chip, 0, f, 0.22f) * 0.42f + saw(chip, 1, f * 1.5f) * 0.18f;
    return voice * fade_in(t, 0.18f) * fade_out(t, 0.9f) * 1.5f;
}
