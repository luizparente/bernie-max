/*
 * voice_pickup.[ch] - SOUND_PICKUP: a bright three-note "got it" chime, for
 *   any item taken.
 */
#include "sound/voice_pickup.h"

#include <math.h>

float voice_pickup(Chip *chip, float t)
{
    static const float freqs[3] = { 784.0f, 1046.5f, 1318.5f };    /* G5 C6 E6 */
    static const float starts[3] = { 0.0f, 0.06f, 0.12f };
    static const float rings[3] = { 0.05f, 0.05f, 0.11f };

    (void)chip;
    float sum = 0.0f;
    for (int k = 0; k < 3; k++) {
        const float local = t - starts[k];
        if (local < 0.0f) {
            continue;
        }
        const float shake = k == 2 ? 1.0f + 0.006f * sinf(TAU * 9.0f * local) : 1.0f;
        const float freq = freqs[k] * shake;
        sum += (0.6f * pulse_at(freq, local, 0.5f) +
                0.25f * sinf(TAU * 2.0f * freq * local)) *
               fade_in(local, 0.002f) * expf(-local / rings[k]);
    }
    return sum;
}
