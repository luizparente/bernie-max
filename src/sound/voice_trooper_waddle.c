/*
 * voice_trooper_waddle.[ch] - SOUND_TROOPER_WADDLE: a waddling step of a trooper on the ice: a small flat slap
 */
#include "sound/voice_trooper_waddle.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_trooper_waddle(Chip *chip, float t)
{
    return (noise(chip, 0, 1300.0f) * 0.3f + sinf(TAU * 190.0f * t) * 0.18f) * expf(-t * 44.0f);
}
