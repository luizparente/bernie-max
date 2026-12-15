/*
 * voice_bell_hit.[ch] - SOUND_BELL_HIT: the ring strikes a foe: a clear 'ping' of struck silver
 */
#include "sound/voice_bell_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bell_hit(Chip *chip, float t)
{
    (void)chip;
    return (sinf(TAU * 2800.0f * t) * 0.4f + sinf(TAU * 4200.0f * t) * 0.2f) * expf(-t / 0.07f);
}
