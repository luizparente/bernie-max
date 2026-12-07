/*
 * voice_snow_scoop.[ch] - SOUND_SNOW_SCOOP: a mild scrape of a hand dragged
 *   through snow.
 */
#include "sound/voice_snow_scoop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snow_scoop(Chip *chip, float t)
{
    const float length = 0.22f;
    const float raw = noise(chip, 0, (float)SYNTH_RATE / 2.0f);
    chip->smooth += 0.2f * (raw - chip->smooth);
    chip->smooth_slow += 0.05f * (raw - chip->smooth_slow);
    const float grain = 0.45f + 0.55f * fabsf(noise(chip, 1, 70.0f));
    const float swell = powf(maxf(sinf(3.14159265f * minf(t / length, 1.0f)), 0.0f), 0.8f);
    return 2.0f * (chip->smooth - chip->smooth_slow) * grain * swell;
}
