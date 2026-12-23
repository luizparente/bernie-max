/*
 * voice_socket_lit.[ch] - SOUND_SOCKET_LIT: a prism socket drinks the light: a rainbow of bells opening outward
 */
#include "sound/voice_socket_lit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_socket_lit(Chip *chip, float t)
{
    (void)chip;
    static const float k_notes[6] = { 659.0f, 831.0f, 988.0f, 1319.0f, 1661.0f, 1976.0f };
    float sum = 0.0f;
    for (int i = 0; i < 6; i++) {
        const float at = t - 0.06f * (float)i;
        if (at >= 0.0f) {
            sum += (sinf(TAU * k_notes[i] * at) + 0.3f * sinf(TAU * k_notes[i] * 2.01f * at)) * 0.1f * expf(-at / 0.4f);
        }
    }
    return sum * fade_out(t, 1.0f);
}
