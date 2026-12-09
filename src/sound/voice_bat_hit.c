/*
 * voice_bat_hit.[ch] - SOUND_BAT_HIT: a small sharp "eek" as a bat is knocked out of the screen.
 */
#include "sound/voice_bat_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bat_hit(Chip *chip, float t)
{
    const float freq = 700.0f + 2600.0f * expf(-14.0f * t);
    return pulse(chip, 0, freq, 0.3f) * 0.6f * fade_in(t, 0.002f) * fade_out(t, 0.22f) +
           noise(chip, 1, 2500.0f) * 0.5f * expf(-t / 0.012f);
}
