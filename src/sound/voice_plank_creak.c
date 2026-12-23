/*
 * voice_plank_creak.[ch] - SOUND_PLANK_CREAK: a bamboo plank starts to give under him: a hollow creak with two little cracks.
 */
#include "sound/voice_plank_creak.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_plank_creak(Chip *chip, float t)
{
    const float creak = saw(chip, 0, 130.0f + 260.0f * t + 25.0f * sinf(TAU * 17.0f * t)) * 0.3f * fade_in(t, 0.02f);
    const float a = noise(chip, 0, 3000.0f) * 0.5f * expf(-t / 0.012f);
    const float b = t > 0.2f ? noise(chip, 0, 3400.0f) * 0.45f * expf(-(t - 0.2f) / 0.012f) : 0.0f;
    const float hollow = sinf(TAU * 420.0f * t) * 0.2f * expf(-t / 0.08f);
    return (creak + a + b + hollow) * fade_in(t, 0.001f) * fade_out(t, 0.36f);
}
