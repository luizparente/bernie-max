/*
 * voice_bird_flap.[ch] - SOUND_BIRD_FLAP: an evil bird's wings: a quick two-part flutter, brighter and snappier than the gull's soft beat.
 */
#include "sound/voice_bird_flap.h"

#include <math.h>

#include "sound/synth.h"

float voice_bird_flap(Chip *chip, float t)
{
    chip->smooth += 0.30f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);      /* brighter than the gull's: a flick, not a puff */
    const float first = fade_in(t, 0.004f) * expf(-t / 0.022f);
    const float second = t > 0.045f ? fade_in(t - 0.045f, 0.004f) * expf(-(t - 0.045f) / 0.028f) * 0.75f : 0.0f;
    return chip->smooth * 2.4f * (first + second) + sinf(TAU * 170.0f * t) * 0.14f * expf(-t / 0.05f);
}
