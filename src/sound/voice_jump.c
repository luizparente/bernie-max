/*
 * voice_jump.[ch] - SOUND_JUMP: a bright rising chirp, after Super Mario Bros.
 */
#include "sound/voice_jump.h"

#include <math.h>

#include "core/mathutil.h"

float voice_jump(Chip *chip, float t)
{
    const float rise = minf(stepped(t) / 0.17f, 1.0f);
    const float freq = 300.0f * powf(2.0f, 1.7f * rise);
    const float lead = pulse(chip, 0, freq, 0.5f);
    const float under = pulse(chip, 1, freq * 0.5f, 0.25f);
    const float level = fade_in(t, 0.002f) *
                        (t < 0.09f ? 1.0f : fade_out(t - 0.09f, 0.19f));
    return (lead + 0.45f * under) * level;
}
