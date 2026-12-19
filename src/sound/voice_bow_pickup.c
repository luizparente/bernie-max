/*
 * voice_bow_pickup.[ch] - SOUND_BOW_PICKUP: he takes the Ghost Bow: a breathy rising shimmer of three ghostly tones over a soft sigh of wind
 */
#include "sound/voice_bow_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bow_pickup(Chip *chip, float t)
{
    const float breath = noise(chip, 0, 2600.0f) * 0.12f * fade_out(t, 0.6f) * fade_in(t, 0.05f);
    const float lift = 1.0f + 0.5f * (t < 0.4f ? t / 0.4f : 1.0f);
    const float sway = 0.5f + 0.5f * sinf(TAU * 7.0f * t);
    const float tones = sinf(TAU * 330.0f * lift * t) * 0.2f + sinf(TAU * 495.0f * lift * t) * 0.16f + sinf(TAU * 660.0f * lift * t) * 0.12f;
    return breath + tones * (0.65f + 0.35f * sway) * fade_out(t, 0.7f) * fade_in(t, 0.02f);
}
