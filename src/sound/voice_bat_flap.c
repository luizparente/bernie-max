/*
 * voice_bat_flap.[ch] - SOUND_BAT_FLAP: a soft leathery flutter of wings.
 */
#include "sound/voice_bat_flap.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bat_flap(Chip *chip, float t)
{
    chip->smooth += 0.18f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    return (chip->smooth * 2.0f + 0.5f * sinf(TAU * (90.0f - 150.0f * t) * t)) * fade_in(t, 0.004f) * expf(-t / 0.035f);
}
