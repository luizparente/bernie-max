/*
 * voice_slide_throw.[ch] - SOUND_SLIDE_THROW: he throws a snowball from the sledge: a crisp whish
 */
#include "sound/voice_slide_throw.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_throw(Chip *chip, float t)
{
    return noise(chip, 0, 2600.0f) * 0.55f * fade_in(t, 0.02f) * fade_out(t, 0.16f) + sinf(TAU * (1500.0f - 5000.0f * t) * t) * 0.2f * fade_out(t, 0.16f);
}
