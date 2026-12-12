/*
 * voice_grunt_wobble.[ch] - SOUND_GRUNT_WOBBLE: a Gumdrop Grunt takes a wobbly step: a soft, rubbery 'boip', mild because it is frequent.
 */
#include "sound/voice_grunt_wobble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_grunt_wobble(Chip *chip, float t)
{
    (void)chip;
    const float freq = 210.0f + 90.0f * sinf(TAU * 14.0f * t) - 480.0f * t;
    return sinf(TAU * freq * t) * fade_in(t, 0.004f) * expf(-t / 0.035f);
}
