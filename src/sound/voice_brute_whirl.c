/*
 * voice_brute_whirl.[ch] - SOUND_BRUTE_WHIRL: the brute whirls the hook on its chain over its head: a rising whirring of links and air
 */
#include "sound/voice_brute_whirl.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_brute_whirl(Chip *chip, float t)
{
    const float rate = 14.0f + 20.0f * clampf(t / 0.4f, 0.0f, 1.0f);
    const float spin = 0.5f + 0.5f * sinf(TAU * rate * t);
    return noise(chip, 0, 2200.0f + 2600.0f * t) * 0.5f * spin * fade_out(t, 0.5f) * fade_in(t, 0.05f) + sinf(TAU * 1230.0f * t) * 0.06f * spin;
}
