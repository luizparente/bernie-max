/*
 * voice_spring_bubble.[ch] - SOUND_SPRING_BUBBLE: a hot-spring geyser stirs: fat bubbles rising quicker and quicker.
 */
#include "sound/voice_spring_bubble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_spring_bubble(Chip *chip, float t)
{
    const float beat = fmodf(t * (7.0f + 9.0f * t), 1.0f);
    const float plop = sinf(TAU * (180.0f + 520.0f * beat + 200.0f * t) * t) * 0.55f * expf(-beat / 0.22f);
    const float simmer = noise(chip, 0, 2400.0f) * 0.14f * (0.4f + t);
    return (plop + simmer) * fade_in(t, 0.04f) * fade_out(t, 0.7f);
}
