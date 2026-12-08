#include "sound/voice_room_shift.h"

#include <math.h>

#include "core/mathutil.h"

float voice_room_shift(Chip *chip, float t)
{
    const float duration = 0.34f;
    const float f0 = 659.3f;                        /* E5 */
    const float f1 = 987.8f;                        /* B5 */
    const float phase = f0 * t + (f1 - f0) * t * t / (2.0f * duration);
    const float tone = 0.65f * sinf(TAU * phase) + 0.18f * sinf(TAU * 2.0f * phase);
    const float body = 0.12f * pulse_at(f0 + (f1 - f0) * t / duration, t, 0.5f);
    const float breath = 0.22f * noise(chip, 0, 9000.0f) * expf(-t / 0.05f);
    return (tone + body + breath) * fade_in(t, 0.012f) * fade_out(t, duration);
}
