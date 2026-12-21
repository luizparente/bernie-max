/*
 * voice_brute_hit.[ch] - SOUND_BRUTE_HIT: the brute is thrown by the last blow: a roaring bellow, a crash of iron and a long clatter
 */
#include "sound/voice_brute_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_brute_hit(Chip *chip, float t)
{
    const float bellow = (saw(chip, 0, 150.0f - 60.0f * t) * 0.4f + saw(chip, 1, 75.0f) * 0.25f) * fade_out(t, 0.4f) * fade_in(t, 0.02f);
    const float crash = sinf(TAU * 520.0f * t) * 0.3f * expf(-t / 0.1f);
    return bellow + crash + noise(chip, 0, 3600.0f) * 0.3f * fade_out(t, 0.7f);
}
