/*
 * voice_cane_break.[ch] - SOUND_CANE_BREAK: a brittle snap and a spray of
 *   glassy tinkles.
 */
#include "sound/voice_cane_break.h"

#include <math.h>

float voice_cane_break(Chip *chip, float t)
{
    static const float freqs[8] = { 2349.0f, 3136.0f, 2794.0f, 3951.0f,
                                    3520.0f, 4699.0f, 3322.0f, 5274.0f };
    static const float starts[8] = { 0.012f, 0.038f, 0.070f, 0.105f,
                                     0.150f, 0.200f, 0.260f, 0.330f };
    static const float levels[8] = { 0.9f, 0.8f, 0.7f, 0.65f,
                                     0.55f, 0.45f, 0.35f, 0.28f };

    const float click = noise(chip, 1, 16000.0f) * expf(-t / 0.008f);
    const float crack = sinf(TAU * (900.0f * t + 2600.0f / 80.0f *
                                    (1.0f - expf(-80.0f * t)))) *
                        expf(-t / 0.012f);

    float tinkles = 0.0f;
    for (int k = 0; k < 8; k++) {
        const float local = t - starts[k];
        if (local >= 0.0f) {
            const float ring = 0.07f + 0.005f * (float)k;
            tinkles += levels[k] *
                       (sinf(TAU * freqs[k] * local) +
                        0.4f * sinf(TAU * 2.76f * freqs[k] * local)) *
                       fade_in(local, 0.001f) * expf(-local / ring);
        }
    }
    return 0.9f * click + 0.5f * crack + 0.5f * tinkles;
}
