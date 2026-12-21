/*
 * voice_harpoon_pickup.[ch] - SOUND_HARPOON_PICKUP: he takes the Narwhal Harpoon: three icy bell tones rising, a shimmer of frost over them
 */
#include "sound/voice_harpoon_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_harpoon_pickup(Chip *chip, float t)
{
    const float a = sinf(TAU * 880.0f * t) * expf(-(t - 0.00f) * 5.0f) * fade_in(t, 0.004f);
    const float b = t > 0.12f ? sinf(TAU * 1175.0f * (t - 0.12f)) * expf(-(t - 0.12f) * 5.0f) : 0.0f;
    const float c = t > 0.24f ? sinf(TAU * 1568.0f * (t - 0.24f)) * expf(-(t - 0.24f) * 4.5f) : 0.0f;
    const float frost = noise(chip, 0, 7000.0f) * 0.07f * (0.5f + 0.5f * sinf(TAU * 11.0f * t)) * fade_out(t, 0.7f);
    return (a + b + c) * 0.22f + frost;
}
