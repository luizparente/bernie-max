/*
 * voice_witch_laugh.[ch] - SOUND_WITCH_LAUGH: the witch's evil laugh: a rising wail, "mwa-ha-ha-ha-ha-ha-ha" (in step with her heaving shoulders: WITCH_HA_HZ), and a long wavering screech.
 */
#include "sound/voice_witch_laugh.h"

#include <math.h>

#include "core/mathutil.h"
#include "core/tuning.h"
#include "sound/synth.h"

float voice_witch_laugh(Chip *chip, float t)
{
    float freq;
    float gate;
    float breath = 0.0f;
    const float cackle_end = WITCH_HA_TO_SECONDS;
    if (t < WITCH_HA_FROM_SECONDS) {
        /* "Mwaaa": a rising wail that wavers. */
        const float p = t / WITCH_HA_FROM_SECONDS;
        freq = (230.0f + 190.0f * p * p) * (1.0f + 0.045f * sinf(TAU * 6.5f * t));
        gate = fade_in(t, 0.06f) * (0.55f + 0.45f * p);
    } else if (t < cackle_end) {
        /* "Ha ha ha ha ha ha ha": each a puff of breath and a voiced scoop down, every one a little higher than the one before. */
        const float beats = (t - WITCH_HA_FROM_SECONDS) * WITCH_HA_HZ;
        const float within = beats - floorf(beats);
        const float k = floorf(beats);
        freq = (350.0f + 34.0f * k) * (1.0f - 0.2f * within);
        gate = fade_in(within, 0.07f) * (within < 0.66f ? 1.0f : fade_out(within - 0.66f, 0.1f)) * (1.0f - 0.35f * within);
        breath = expf(-within * 16.0f);
    } else {
        /* The screech to finish: it climbs, shrieks, and wavers away. */
        const float p = (t - cackle_end) / (WITCH_LAUGH_SECONDS - cackle_end);
        freq = (p < 0.45f ? 520.0f + 640.0f * (p / 0.45f) : 1160.0f - 760.0f * (p - 0.45f) / 0.55f) * (1.0f + 0.07f * sinf(TAU * 9.5f * t));
        gate = fade_in(t - cackle_end, 0.04f) * fade_out(p, 1.0f);
    }
    const float nasal = saw(chip, 0, freq) * 0.5f + pulse(chip, 1, freq * 2.0f, 0.25f) * 0.22f + sine(chip, 2, freq * 3.0f) * 0.1f;
    const float rasp = noise(chip, 0, 5200.0f) * (0.10f + 0.6f * breath);
    return (nasal + rasp) * gate;
}
