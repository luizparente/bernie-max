/*
 * voice_calves_freed.[ch] - SOUND_CALVES_FREED: all five calves are free: a bright jingle of sleigh bells running up and a chorus of bleats, as the coins rain
 */
#include "sound/voice_calves_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_calves_freed(Chip *chip, float t)
{
    const int k = (int)(t / 0.1f);
    const float f = 784.0f * powf(1.122f, (float)(k % 6));
    const float local = fmodf(t, 0.1f);
    const float bell = (sinf(TAU * f * t) * 0.3f + sinf(TAU * f * 2.76f * t) * 0.12f) * expf(-local / 0.07f) * fade_out(t, 1.0f);
    const float bleat = t > 0.5f ? pulse(chip, 0, 760.0f + 140.0f * sinf(TAU * 8.0f * t), 0.3f) * 0.14f * fade_out(t - 0.5f, 0.5f) : 0.0f;
    return bell + bleat + noise(chip, 0, 9000.0f) * 0.06f * fade_out(t, 0.7f);
}
