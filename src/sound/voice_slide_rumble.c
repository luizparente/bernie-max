/*
 * voice_slide_rumble.[ch] - SOUND_SLIDE_RUMBLE: the avalanche begins: a deep growl that swells from the far side of the mountain
 */
#include "sound/voice_slide_rumble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_slide_rumble(Chip *chip, float t)
{
    const float grow = fade_in(t, 0.8f);
    const float rumble = noise(chip, 0, 150.0f) * 0.55f + sinf(TAU * 34.0f * t) * 0.45f * (0.7f + 0.3f * sinf(TAU * 7.0f * t));
    const float crackle = noise(chip, 1, 2600.0f) * 0.14f * (0.5f + 0.5f * sinf(TAU * 19.0f * t));
    return (rumble + crackle) * grow * grow * fade_out(t, 1.6f) * 1.6f;
}
