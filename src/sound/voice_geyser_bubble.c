/*
 * voice_geyser_bubble.[ch] - SOUND_GEYSER_BUBBLE: a geyser hole bubbles before it erupts: a low hiss and little plops
 */
#include "sound/voice_geyser_bubble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_geyser_bubble(Chip *chip, float t)
{
    const float hiss = noise(chip, 0, 1500.0f) * 0.1f * fade_in(t, 0.2f);
    const float plops = sinf(TAU * (320.0f + 260.0f * sinf(TAU * 17.0f * t)) * t) * 0.18f * (0.5f + 0.5f * sinf(TAU * 14.0f * t)) * fade_in(t, 0.1f);
    return (hiss + plops) * fade_out(t, 0.08f);
}
