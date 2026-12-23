/*
 * voice_fairies_freed.[ch] - SOUND_FAIRIES_FREED: all five snow-fairies are free: a choir of bells rising into a chord
 */
#include "sound/voice_fairies_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_fairies_freed(Chip *chip, float t)
{
    (void)chip;
    static const float k_notes[7] = { 1047.0f, 1319.0f, 1568.0f, 2093.0f, 2637.0f, 3136.0f, 4186.0f };
    float sum = 0.0f;
    for (int i = 0; i < 7; i++) {
        const float at = t - 0.1f * (float)i;
        if (at >= 0.0f) {
            sum += (sinf(TAU * k_notes[i] * at) + 0.2f * sinf(TAU * k_notes[i] * 2.0f * at)) * 0.09f * expf(-at / 0.5f);
        }
    }
    return sum * fade_out(t, 1.3f);
}
