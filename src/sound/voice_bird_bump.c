/*
 * voice_bird_bump.[ch] - SOUND_BIRD_BUMP: an evil bird meets the plane: a startled, squeaking "QWAK" and a puff of feathers.
 */
#include "sound/voice_bird_bump.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bird_bump(Chip *chip, float t)
{
    const float arch = t < 0.09f ? t / 0.09f : 1.0f - 0.7f * minf((t - 0.09f) / 0.2f, 1.0f);     /* up, then down */
    const float freq = 620.0f + 1150.0f * arch;
    const float squawk = (pulse(chip, 0, freq, 0.3f) * 0.5f + saw(chip, 1, freq * 0.5f) * 0.25f) * fade_in(t, 0.004f) * fade_out(t, 0.3f);
    chip->smooth += 0.2f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float feathers = chip->smooth * 1.5f * expf(-t / 0.06f);
    return squawk + feathers + sine(chip, 2, 110.0f * expf(-t / 0.05f) + 55.0f) * 0.5f * expf(-t / 0.05f);
}
