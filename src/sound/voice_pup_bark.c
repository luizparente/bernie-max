/*
 * voice_pup_bark.[ch] - SOUND_PUP_BARK: a sled-dog pup yaps twice: a high, eager bark
 */
#include "sound/voice_pup_bark.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_pup_bark(Chip *chip, float t)
{
    float out = 0.0f;
    const float starts[2] = { 0.0f, 0.2f };
    for (int i = 0; i < 2; i++) {
        const float u = t - starts[i];
        if (u > 0.0f && u < 0.16f) {
            const float f = 760.0f - 380.0f * u / 0.16f + 40.0f * (float)i;
            out += (pulse(chip, i, f, 0.35f) * 0.3f + noise(chip, i, 2400.0f) * 0.08f) * fade_in(u, 0.01f) * fade_out(u, 0.16f);
        }
    }
    return out;
}
