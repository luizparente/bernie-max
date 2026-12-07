/*
 * voice_boomerang_catch.[ch] - SOUND_BOOMERANG_CATCH: a leathery slap and a
 *   rising two-note chime.
 */
#include "sound/voice_boomerang_catch.h"

#include <math.h>

#include "sound/synth.h"

float voice_boomerang_catch(Chip *chip, float t)
{
    chip->smooth += 0.3f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float slap = chip->smooth * 2.2f * fade_in(t, 0.0008f) * expf(-t / 0.018f);
    const float thump = sinf(TAU * (60.0f + 110.0f * expf(-45.0f * t)) * t) *
                        expf(-t / 0.05f);

    static const float k_freq[2] = { 1568.0f, 2349.0f };    /* G6, D7 */
    static const float k_start[2] = { 0.030f, 0.085f };
    float chime = 0.0f;
    for (int k = 0; k < 2; k++) {
        const float local = t - k_start[k];
        if (local >= 0.0f) {
            chime += (sinf(TAU * k_freq[k] * local) +
                      0.4f * sinf(TAU * 2.76f * k_freq[k] * local)) *
                     fade_in(local, 0.001f) * expf(-local / 0.12f);
        }
    }
    const float local = t - 0.11f;
    const float glitter = local >= 0.0f
        ? sinf(TAU * 4698.0f * local) * expf(-local / 0.045f) : 0.0f;
    return 0.9f * slap + 0.8f * thump + 0.55f * chime + 0.2f * glitter;
}
