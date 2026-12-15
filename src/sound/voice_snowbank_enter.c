/*
 * voice_snowbank_enter.[ch] - SOUND_SNOWBANK_ENTER: he dives into a snowbank tunnel: a soft whump and a slide of snow
 */
#include "sound/voice_snowbank_enter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snowbank_enter(Chip *chip, float t)
{
    return sinf(TAU * 85.0f * t) * expf(-t / 0.09f) * 0.6f + noise(chip, 0, 1400.0f) * 0.4f * fade_in(t, 0.03f) * fade_out(t, 0.5f);
}
