/*
 * voice_bird_lunge.[ch] - SOUND_BIRD_LUNGE: an evil bird strikes: a sharp rising "kyee" that tears into a rush of air.
 */
#include "sound/voice_bird_lunge.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bird_lunge(Chip *chip, float t)
{
    const float rise = minf(t / 0.13f, 1.0f);
    const float freq = (1500.0f + 1200.0f * rise) * (1.0f + 0.03f * sinf(TAU * 34.0f * t));
    const float shriek = (saw(chip, 0, freq) * 0.45f + pulse(chip, 1, freq * 2.0f, 0.18f) * 0.15f) * fade_in(t, 0.006f) * fade_out(t, 0.2f);
    chip->smooth += 0.16f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float rush = chip->smooth * 1.8f * fade_in(t, 0.05f) * fade_out(t, 0.34f);          /* the air it tears through */
    return shriek + rush;
}
