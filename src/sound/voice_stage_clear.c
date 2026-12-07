/*
 * voice_stage_clear.[ch] - SOUND_STAGE_CLEAR: the fanfare when a stage is won.
 */
#include "sound/voice_stage_clear.h"

#include <math.h>

/* One note `local` seconds after it began: held for `hold`, then it rings out. */
static float note(float freq, float local, float hold, float ring, float duty)
{
    if (local < 0.0f) {
        return 0.0f;
    }
    const float env = local < hold ? 1.0f : expf(-(local - hold) / ring);
    return (0.6f * pulse_at(freq, local, duty) +
            0.25f * sinf(TAU * 2.0f * freq * local)) *
           fade_in(local, 0.002f) * env;
}

float voice_stage_clear(Chip *chip, float t)
{
    /* G4 C5 E5 G5, then E5 G5, then the high C. */
    static const float freqs[6] = { 392.0f, 523.25f, 659.25f, 783.99f, 659.25f, 783.99f };
    static const float starts[6] = { 0.00f, 0.11f, 0.22f, 0.33f, 0.55f, 0.66f };
    static const float holds[6] = { 0.06f, 0.06f, 0.06f, 0.12f, 0.06f, 0.06f };

    (void)chip;
    float sum = 0.0f;
    for (int k = 0; k < 6; k++) {
        sum += note(freqs[k], t - starts[k], holds[k], 0.05f, 0.25f);
    }
    /* The last note, held, with its chord under it and a slight shake. */
    const float local = t - 0.80f;
    if (local >= 0.0f) {
        const float shake = 1.0f + 0.005f * sinf(TAU * 6.5f * local) * fade_in(local, 0.25f);
        sum += 1.1f * note(1046.5f * shake, local, 0.50f, 0.28f, 0.5f);
        sum += 0.45f * note(659.25f, local, 0.50f, 0.28f, 0.25f);
        sum += 0.45f * note(783.99f, local, 0.50f, 0.28f, 0.25f);
    }
    return sum;
}
