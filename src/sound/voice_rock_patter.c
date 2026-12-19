/*
 * voice_rock_patter.[ch] - SOUND_ROCK_PATTER: a pebble falls from the roof: a dry tick, mild because there are many.
 */
#include "sound/voice_rock_patter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_rock_patter(Chip *chip, float t)
{
    return noise(chip, 0, 6000.0f) * expf(-t / 0.008f) * 0.4f + sinf(TAU * 3100.0f * t) * expf(-t / 0.006f) * 0.2f;
}
