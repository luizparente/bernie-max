/*
 * voice_lever_clunk.[ch] - SOUND_LEVER_CLUNK: a switch lever is thrown: a heavy iron clunk and a click.
 */
#include "sound/voice_lever_clunk.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_lever_clunk(Chip *chip, float t)
{
    (void)chip;
    return sinf(TAU * 140.0f * t) * expf(-t / 0.06f) * 0.8f + sinf(TAU * 900.0f * t) * expf(-fmaxf(t - 0.05f, 0.0f) / 0.01f) * (t > 0.05f ? 0.3f : 0.0f);
}
