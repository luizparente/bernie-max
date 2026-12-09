/*
 * voice_bat_screech.[ch] - SOUND_BAT_SCREECH: a shrill falling shriek as a bat dives.
 */
#include "sound/voice_bat_screech.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bat_screech(Chip *chip, float t)
{
    const float freq = (1400.0f + 2600.0f * expf(-5.0f * t)) * (1.0f + 0.05f * sinf(TAU * 38.0f * t));
    return saw(chip, 0, freq) * 0.5f * fade_in(t, 0.006f) * fade_out(t, 0.28f) +
           pulse(chip, 1, freq * 1.5f, 0.2f) * 0.25f * fade_out(t, 0.2f);
}
