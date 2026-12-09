/*
 * voice_lava_bubble.[ch] - SOUND_LAVA_BUBBLE: a soft low "blup" of a bubble bursting in the lava.
 */
#include "sound/voice_lava_bubble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_lava_bubble(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * (110.0f + 220.0f * minf(t / 0.05f, 1.0f)) * t) * fade_in(t, 0.004f) * expf(-t / 0.05f);
}
