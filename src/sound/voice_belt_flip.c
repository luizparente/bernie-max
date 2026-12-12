/*
 * voice_belt_flip.[ch] - SOUND_BELT_FLIP: a belt takes up the other way: a gear 'clunk' and a rising whir.
 */
#include "sound/voice_belt_flip.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_belt_flip(Chip *chip, float t)
{
    const float clunk = sinf(TAU * (60.0f + 180.0f * expf(-18.0f * t)) * t) * expf(-t / 0.06f);
    const float whir = saw(chip, 0, 140.0f + 520.0f * t / 0.32f) * 0.25f * fade_in(t, 0.03f) * fade_out(t, 0.32f);
    return clunk * 0.8f + whir;
}
