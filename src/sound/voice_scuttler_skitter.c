/*
 * voice_scuttler_skitter.[ch] - SOUND_SCUTTLER_SKITTER: a barnacle scuttler scuttles along the planks: a quick run of tiny hard clicks
 */
#include "sound/voice_scuttler_skitter.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_scuttler_skitter(Chip *chip, float t)
{
    const float tick = fmodf(t * 44.0f, 1.0f);
    return noise(chip, 0, 6000.0f) * 0.45f * expf(-tick / 0.12f) * fade_out(t, 0.18f) + pulse(chip, 0, 2400.0f, 0.25f) * 0.1f * expf(-tick / 0.1f);
}
