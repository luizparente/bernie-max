/*
 * voice_trundler_topple.[ch] - SOUND_TRUNDLER_TOPPLE: a tin soldier is tipped over: a clatter of tin and a wind-up key running down in ratchets.
 */
#include "sound/voice_trundler_topple.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_trundler_topple(Chip *chip, float t)
{
    float sum = 0.0f;
    for (int k = 0; k < 4; k++) {
        const float at = (float)k * 0.07f + (float)(k * k) * 0.015f;
        const float local = t - at;
        sum += local > 0.0f ? sinf(TAU * (1500.0f + 320.0f * (float)k) * local) * expf(-local / 0.03f) * 0.5f : 0.0f;
    }
    const float ratchet = t > 0.2f && sinf(TAU * (30.0f - 40.0f * (t - 0.2f)) * t) > 0.7f ? noise(chip, 0, 4000.0f) * 0.25f * fade_out(t, 0.5f) : 0.0f;
    return sum + ratchet;
}
