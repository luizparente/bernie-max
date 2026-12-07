/*
 * voice_punch.[ch] - SOUND_PUNCH: a snappy noise "pow" over a falling blip,
 *   after Alex Kidd.
 */
#include "sound/voice_punch.h"

#include <math.h>

#include "core/mathutil.h"

float voice_punch(Chip *chip, float t)
{
    const float crack = noise(chip, 0, 12000.0f - 9000.0f * minf(t / 0.06f, 1.0f)) *
                        expf(-t / 0.022f);
    const float blip = pulse(chip, 0, 160.0f + 900.0f * expf(-22.0f * stepped(t)),
                             0.5f) * fade_out(t, 0.13f);
    const float thump = sine(chip, 1, 55.0f + 70.0f * expf(-35.0f * t)) *
                        expf(-t / 0.06f);
    return 0.8f * crack + 0.5f * blip + 0.9f * thump;
}
