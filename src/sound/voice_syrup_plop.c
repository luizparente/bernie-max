/*
 * voice_syrup_plop.[ch] - SOUND_SYRUP_PLOP: Bernie drops into a syrup pit: a fat rising 'bloop', a thick slow glug and a last sticky 'schlup'.
 */
#include "sound/voice_syrup_plop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_syrup_plop(Chip *chip, float t)
{
    chip->smooth += 0.15f * (noise(chip, 0, (float)SYNTH_RATE / 3.0f) - chip->smooth);
    const float bloop = sinf(TAU * (110.0f + 190.0f * (1.0f - expf(-14.0f * t))) * t) * expf(-t / 0.2f);
    const float glug = sinf(TAU * (70.0f + 25.0f * sinf(TAU * 9.0f * t)) * t) * fade_in(t, 0.05f) * expf(-(t - 0.05f) / 0.3f) * 0.55f;
    const float schlup = (t > 0.34f) ? sinf(TAU * (520.0f - 650.0f * (t - 0.34f)) * (t - 0.34f)) * fade_in(t - 0.34f, 0.005f) * expf(-(t - 0.34f) / 0.07f) * 0.5f : 0.0f;
    return 0.9f * bloop + glug + schlup + chip->smooth * 0.35f * expf(-t / 0.15f);
}
