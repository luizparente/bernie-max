/*
 * voice_slide_gift.[ch] - SOUND_SLIDE_GIFT: he catches a gift box: a warm rising chord of bells
 */
#include "sound/voice_slide_gift.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_gift(Chip *chip, float t)
{
    static const float k_hz[4] = { 784.0f, 988.0f, 1175.0f, 1568.0f };
    float sum = 0.0f;
    for (int k = 0; k < 4; k++) {
        const float start = 0.07f * (float)k;
        if (t >= start) {
            sum += (sinf(TAU * k_hz[k] * (t - start)) + 0.3f * sinf(TAU * 2.0f * k_hz[k] * (t - start))) * expf(-(t - start) / 0.18f);
        }
    }
    (void)chip;
    return sum * 0.3f;
}
