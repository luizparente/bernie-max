/*
 * voice_barney_yip.[ch] - SOUND_BARNEY_YIP: he has seen a coin: one short bright yip that leaps up
 */
#include "sound/voice_barney_yip.h"

#include <math.h>

#include "core/mathutil.h"

float voice_barney_yip(Chip *chip, float t)
{
    const float length = 0.13f;
    const float u = minf(t / length, 1.0f);
    const float f = 640.0f + 520.0f * sinf(u * 2.2f);
    const float voice = saw(chip, 0, f) * 0.22f + sine(chip, 1, f) * 0.24f + noise(chip, 0, 2600.0f) * 0.12f * expf(-t / 0.012f);
    return voice * fade_in(t, 0.004f) * fade_out(t, length);
}
