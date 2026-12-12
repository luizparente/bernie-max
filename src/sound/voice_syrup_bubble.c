/*
 * voice_syrup_bubble.[ch] - SOUND_SYRUP_BUBBLE: a bubble bursts in the syrup: a slow, soft, sticky 'blop', now and then.
 */
#include "sound/voice_syrup_bubble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_syrup_bubble(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * (150.0f + 120.0f * minf(t / 0.08f, 1.0f)) * t) * fade_in(t, 0.006f) * expf(-t / 0.07f);
}
