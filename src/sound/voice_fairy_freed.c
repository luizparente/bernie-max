/*
 * voice_fairy_freed.[ch] - SOUND_FAIRY_FREED: a snow-fairy flies free: a giggling flutter of tiny bells
 */
#include "sound/voice_fairy_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_fairy_freed(Chip *chip, float t)
{
    static const float k_notes[5] = { 2093.0f, 2637.0f, 2349.0f, 3136.0f, 3520.0f };
    float sum = 0.0f;
    for (int i = 0; i < 5; i++) {
        const float at = t - 0.08f * (float)i;
        if (at >= 0.0f) {
            sum += sinf(TAU * k_notes[i] * at) * 0.17f * expf(-at / 0.1f);
        }
    }
    return sum + noise(chip, 0, 3000.0f) * 0.07f * pulse_at(24.0f, t, 0.5f) * fade_out(t, 0.7f);
}
