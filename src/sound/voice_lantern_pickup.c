/*
 * voice_lantern_pickup.[ch] - SOUND_LANTERN_PICKUP: the Fire Lantern taken.
 */
#include "sound/voice_lantern_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_lantern_pickup(Chip *chip, float t)
{
    chip->smooth += 0.12f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float whump = (chip->smooth * 2.0f + sinf(TAU * (55.0f + 70.0f * expf(-18.0f * t)) * t)) *
                        fade_in(t, 0.004f) * expf(-t / 0.09f);

    static const float k_freq[3] = { 440.0f, 523.25f, 659.25f };   /* A4, C5, E5: a rising minor triad */
    static const float k_start[3] = { 0.06f, 0.11f, 0.16f };
    float chord = 0.0f;
    for (int k = 0; k < 3; k++) {
        const float local = t - k_start[k];
        if (local >= 0.0f) {
            chord += (pulse(chip, 1 + k, k_freq[k], 0.25f) + 0.6f * sinf(TAU * k_freq[k] * 1.005f * local)) *
                     fade_in(local, 0.002f) * expf(-local / 0.16f);
        }
    }
    return 0.9f * whump + 0.4f * chord;
}
