/*
 * voice_spring_charm.[ch] - SOUND_SPRING_CHARM: a hidden charm from a fog bank: a small temple bell and three twinkles.
 */
#include "sound/voice_spring_charm.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_spring_charm(Chip *chip, float t)
{
    (void)chip;
    const float bell = (sinf(TAU * 784.0f * t) * 0.34f + sinf(TAU * 2112.0f * t) * 0.12f + sinf(TAU * 3140.0f * t) * 0.06f) * expf(-t / 0.22f);
    float twinkles = 0.0f;
    for (int i = 0; i < 3; i++) {
        const float since = t - 0.16f - 0.1f * (float)i;
        if (since > 0.0f) {
            twinkles += sinf(TAU * (2349.0f + 392.0f * (float)i) * since) * 0.18f * expf(-since / 0.06f);
        }
    }
    return (bell + twinkles) * fade_in(t, 0.003f) * fade_out(t, 0.65f);
}
