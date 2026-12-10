/*
 * voice_icy_sword_pickup.[ch] - SOUND_ICY_SWORD_PICKUP: the Icy Sword taken: a deep ring and a rising frost shimmer.
 */
#include "sound/voice_icy_sword_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_icy_sword_pickup(Chip *chip, float t)
{
    (void)chip;
    const float ring = sinf(TAU * 392.0f * t) * 0.5f + sinf(TAU * 784.0f * t) * 0.3f + sinf(TAU * 1176.0f * t) * 0.15f;
    float shimmer = 0.0f;
    for (int k = 0; k < 5; k++) {
        const float at = 0.07f * (float)k;
        if (t > at) {
            shimmer += sinf(TAU * (1400.0f * powf(1.26f, (float)k)) * (t - at)) * expf(-(t - at) / 0.1f) * 0.22f;
        }
    }
    return ring * fade_in(t, 0.004f) * expf(-t / 0.35f) + shimmer;
}
