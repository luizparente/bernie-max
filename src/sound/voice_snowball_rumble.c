/*
 * voice_snowball_rumble.[ch] - SOUND_SNOWBALL_RUMBLE: a giant snowball is coming: a low rumble that grows, with the crackle of snow shaking loose
 */
#include "sound/voice_snowball_rumble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_snowball_rumble(Chip *chip, float t)
{
    const float grow = fade_in(t, 1.5f);
    const float rumble = noise(chip, 0, 220.0f) * 0.55f + sinf(TAU * 46.0f * t) * 0.45f * (0.7f + 0.3f * sinf(TAU * 9.0f * t));
    const float crackle = noise(chip, 1, 3200.0f) * 0.18f * (0.5f + 0.5f * sinf(TAU * 23.0f * t));
    return (rumble + crackle) * grow * grow * fade_out(t, 1.8f) * 1.6f;
}
