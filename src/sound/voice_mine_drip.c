/*
 * voice_mine_drip.[ch] - SOUND_MINE_DRIP: a drop of water falls somewhere in the dark: a clear 'plink' that falls in pitch.
 */
#include "sound/voice_mine_drip.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_mine_drip(Chip *chip, float t)
{
    (void)chip;
    const float freq = 900.0f + 1000.0f * expf(-18.0f * t);
    return sinf(TAU * freq * t) * fade_in(t, 0.002f) * expf(-t / 0.06f) * 0.5f;
}
