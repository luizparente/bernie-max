/*
 * voice_ice_breakthrough.[ch] - SOUND_ICE_BREAKTHROUGH: a sealion smashes up through the ice: a thunderous crash, glassy shards and a wall of water.
 */
#include "sound/voice_ice_breakthrough.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_ice_breakthrough(Chip *chip, float t)
{
    chip->smooth += (0.45f * expf(-t / 0.15f) + 0.04f) * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float boom = sinf(TAU * (38.0f + 90.0f * expf(-9.0f * t)) * t) * expf(-t / 0.3f);
    const float crash = chip->smooth * 3.0f * fade_in(t, 0.002f) * expf(-t / 0.22f);
    const float shatter = noise(chip, 1, 9000.0f) * 0.4f * expf(-t / 0.12f) * (0.5f + 0.5f * sinf(TAU * 70.0f * t));
    float tinkle = 0.0f;
    for (int k = 0; k < 4; k++) {
        const float at = 0.05f + 0.09f * (float)k;
        if (t > at) {
            tinkle += sinf(TAU * (2600.0f + 700.0f * (float)k) * (t - at)) * expf(-(t - at) / 0.06f) * 0.18f;
        }
    }
    const float water = noise(chip, 2, 4200.0f) * 0.4f * fade_in(t, 0.08f) * fade_out(t, 0.7f);
    return 0.9f * boom + 0.7f * crash + shatter + tinkle + water;
}
