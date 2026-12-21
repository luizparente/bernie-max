/*
 * voice_harpoon_pierce.[ch] - SOUND_HARPOON_PIERCE: the charged harpoon goes through a cracked wall: glass shattering and bright pings that fall away
 */
#include "sound/voice_harpoon_pierce.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_harpoon_pierce(Chip *chip, float t)
{
    const float shatter = noise(chip, 0, 9000.0f) * 0.3f * expf(-t * 9.0f) * fade_in(t, 0.002f);
    const float pings = (sinf(TAU * 2400.0f * t) * expf(-t * 12.0f) + sinf(TAU * 1800.0f * (t - 0.05f)) * expf(-(t - 0.05f) * 12.0f) * (t > 0.05f ? 1.0f : 0.0f) + sinf(TAU * 3100.0f * (t - 0.11f)) * expf(-(t - 0.11f) * 14.0f) * (t > 0.11f ? 1.0f : 0.0f)) * 0.1f;
    const float boom = sinf(TAU * 80.0f * t) * 0.3f * expf(-t * 18.0f);
    return shatter + pings + boom;
}
