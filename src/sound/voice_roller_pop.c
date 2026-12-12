/*
 * voice_roller_pop.[ch] - SOUND_ROLLER_POP: a rolling toy is popped by a blow: a plastic 'pok'.
 */
#include "sound/voice_roller_pop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_roller_pop(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * (300.0f + 1200.0f * expf(-25.0f * t)) * t) * expf(-t / 0.05f);
}
