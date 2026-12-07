/*
 * voice_cane_throw.[ch] - SOUND_CANE_THROW: a whoosh with a spinning whistle,
 *   for a cane let fly.
 */
#include "sound/voice_cane_throw.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cane_throw(Chip *chip, float t)
{
    const float length = 0.30f;
    const float pass = maxf(sinf(3.14159265f * minf(t / length, 1.0f)), 0.0f);
    const float swell = powf(pass, 1.5f);
    const float raw = noise(chip, 0, (float)SYNTH_RATE / 2.0f);
    chip->smooth += (0.34f - 0.22f * swell) * (raw - chip->smooth);
    chip->smooth_slow += 0.04f * (raw - chip->smooth_slow);
    const float air = (chip->smooth - chip->smooth_slow) * swell;

    const float whistle = sine(chip, 1, 700.0f + 800.0f * pass) *
                          (0.55f + 0.45f * sinf(TAU * 26.0f * t)) * swell;
    const float tick = sinf(TAU * 3136.0f * t) * expf(-t / 0.012f);
    return 2.2f * air + 0.28f * whistle + 0.3f * tick;
}
