/*
 * voice_slide_banner.[ch] - SOUND_SLIDE_BANNER: he passes a ramp's banner: three rising bells, a ding-ding-dong
 */
#include "sound/voice_slide_banner.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_banner(Chip *chip, float t)
{
    static const float k_hz[3] = { 659.0f, 880.0f, 1319.0f };
    float sum = 0.0f;
    for (int k = 0; k < 3; k++) {
        const float start = 0.1f * (float)k;
        if (t >= start) {
            sum += (sinf(TAU * k_hz[k] * (t - start)) + 0.25f * sinf(TAU * 3.0f * k_hz[k] * (t - start))) * expf(-(t - start) / 0.12f);
        }
    }
    (void)chip;
    return sum * 0.4f;
}
