/*
 * voice_slide_ice_shatter.[ch] - SOUND_SLIDE_ICE_SHATTER: a block of ice breaks: a bright glassy shatter of falling shards
 */
#include "sound/voice_slide_ice_shatter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_ice_shatter(Chip *chip, float t)
{
    float shards = 0.0f;
    for (int k = 0; k < 6; k++) {
        const float start = 0.012f * (float)k * (float)(1 + k % 3);
        if (t >= start) {
            shards += sinf(TAU * (2100.0f + 970.0f * (float)k + 130.0f * (float)(k * k % 5)) * (t - start)) * expf(-(t - start) / (0.04f + 0.03f * (float)k)) / (1.0f + 0.2f * (float)k);
        }
    }
    return shards * 0.5f + noise(chip, 0, 7000.0f) * 0.4f * expf(-t / 0.12f);
}
