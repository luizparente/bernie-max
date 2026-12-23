/*
 * voice_prism_chime.[ch] - SOUND_PRISM_CHIME: a prism sprite gathers light: a rising chime, four notes climbing with the rose flash
 */
#include "sound/voice_prism_chime.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_prism_chime(Chip *chip, float t)
{
    (void)chip;
    static const float k_notes[4] = { 1047.0f, 1319.0f, 1568.0f, 2093.0f };
    float sum = 0.0f;
    for (int i = 0; i < 4; i++) {
        const float at = t - 0.11f * (float)i;
        if (at >= 0.0f) {
            sum += (sinf(TAU * k_notes[i] * at) + 0.35f * sinf(TAU * k_notes[i] * 2.76f * at)) * 0.15f * expf(-at / 0.14f);
        }
    }
    return sum * fade_out(t, 0.5f);
}
