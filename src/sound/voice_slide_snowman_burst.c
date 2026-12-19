/*
 * voice_slide_snowman_burst.[ch] - SOUND_SLIDE_SNOWMAN_BURST: he bursts a snowman: a soft 'poof' of snow and a rattle of coal
 */
#include "sound/voice_slide_snowman_burst.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_snowman_burst(Chip *chip, float t)
{
    const float poof = noise(chip, 0, 1400.0f) * 0.6f * expf(-t / 0.12f) * fade_in(t, 0.004f) + sinf(TAU * (180.0f - 80.0f * t) * t) * 0.5f * expf(-t / 0.07f);
    const float coal = sinf(TAU * 2400.0f * t) * 0.25f * (fmodf(t * 22.0f, 1.0f) < 0.25f ? 1.0f : 0.0f) * fade_in(t, 0.06f) * fade_out(t, 0.5f);
    return poof + coal;
}
