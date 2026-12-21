/*
 * voice_calf_crack.[ch] - SOUND_CALF_CRACK: a stall gate cracks under the blow: splintering timber and a startled little bleat
 */
#include "sound/voice_calf_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_calf_crack(Chip *chip, float t)
{
    const float splinter = noise(chip, 0, 4400.0f) * 0.5f * expf(-t / 0.06f) * (0.6f + 0.4f * sinf(TAU * 40.0f * t));
    const float bleat = t > 0.1f ? (pulse(chip, 0, 620.0f + 120.0f * t, 0.3f) * 0.16f) * fade_out(t - 0.1f, 0.22f) : 0.0f;
    return splinter + bleat + sinf(TAU * 140.0f * t) * 0.3f * expf(-t / 0.05f);
}
