/*
 * voice_squawk.[ch] - The penguin's indignant "wak!", shared by its hit and
 *   its banish.
 */
#include "sound/voice_squawk.h"

#include <math.h>

#include "core/mathutil.h"

float squawk(Chip *chip, float st, float pitch, float rise, float length)
{
    if (st <= 0.0f) {
        return 0.0f;
    }
    const float bend = 1.0f + rise * minf(st / 0.05f, 1.0f) -
                       0.7f * rise * minf(maxf(st - 0.05f, 0.0f) / 0.15f, 1.0f);
    const float freq = pitch * bend * (1.0f + 0.04f * sinf(TAU * 32.0f * st));
    const float rasp = 0.6f * saw(chip, 1, freq) + 0.4f * saw(chip, 2, freq * 1.5f);
    return tanhf(2.5f * rasp) * fade_in(st, 0.004f) * fade_out(st, length);
}
