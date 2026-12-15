/*
 * voice_travelers_freed.[ch] - SOUND_TRAVELERS_FREED: all five travelers are free: a warm, wide rising chord of bells, as coins fall
 */
#include "sound/voice_travelers_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_travelers_freed(Chip *chip, float t)
{
    (void)chip;
    float out = 0.0f;
    static const float hz[5] = { 392.0f, 494.0f, 587.0f, 784.0f, 988.0f };
    for (int k = 0; k < 5; k++) {
        const float at = t - 0.1f * (float)k;
        if (at > 0.0f) {
            out += (sinf(TAU * hz[k] * at) * 0.25f + sinf(TAU * hz[k] * 2.0f * at) * 0.08f) * expf(-at / 0.5f);
        }
    }
    return out;
}
