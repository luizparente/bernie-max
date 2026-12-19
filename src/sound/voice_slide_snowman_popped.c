/*
 * voice_slide_snowman_popped.[ch] - SOUND_SLIDE_SNOWMAN_POPPED: a snowball sets a snowman off from afar: a comic rising 'bloop' and a pop
 */
#include "sound/voice_slide_snowman_popped.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_snowman_popped(Chip *chip, float t)
{
    return sinf(TAU * (250.0f + 3200.0f * t) * t) * 0.5f * expf(-t / 0.12f) + noise(chip, 0, 4000.0f) * 0.3f * expf(-t / 0.02f);
}
