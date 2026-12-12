/*
 * voice_spring_boing.[ch] - SOUND_SPRING_BOING: a gumdrop spring throws him: a springy 'boi-oi-oing' that wobbles up in pitch, with a soft rubbery thump.
 */
#include "sound/voice_spring_boing.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_spring_boing(Chip *chip, float t)
{
    (void)chip;
    const float wob = 1.0f + 0.12f * sinf(TAU * 22.0f * t);
    const float f = (210.0f + 520.0f * minf(t / 0.3f, 1.0f)) * wob;
    const float thump = sinf(TAU * 90.0f * t) * expf(-t / 0.03f) * 0.5f;
    return sinf(TAU * f * t) * fade_in(t, 0.004f) * expf(-t / 0.22f) * 0.6f + thump;
}
