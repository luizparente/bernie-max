/*
 * voice_wanderer_hit.[ch] - SOUND_WANDERER_HIT: a Bone Wanderer is struck: a clatter of bones flying apart
 */
#include "sound/voice_wanderer_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_wanderer_hit(Chip *chip, float t)
{
    float out = 0.0f;
    for (int k = 0; k < 5; k++) {
        const float at = t - 0.035f * (float)k;
        if (at > 0.0f) {
            out += sinf(TAU * (700.0f + 230.0f * (float)k) * at) * expf(-at / 0.018f) * 0.4f;
        }
    }
    return out + noise(chip, 0, 6000.0f) * 0.4f * expf(-t / 0.03f);
}
