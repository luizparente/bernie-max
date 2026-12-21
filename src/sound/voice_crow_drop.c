/*
 * voice_crow_drop.[ch] - SOUND_CROW_DROP: the crow lets the horseshoe go: a small iron clink and a thin whistle falling away
 */
#include "sound/voice_crow_drop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_crow_drop(Chip *chip, float t)
{
    (void)chip;
    const float clink = sinf(TAU * 1980.0f * t) * 0.2f * expf(-t / 0.05f);
    const float whistle = t > 0.05f ? sinf(TAU * (1500.0f - 1100.0f * clampf((t - 0.05f) / 0.6f, 0.0f, 1.0f)) * t) * 0.1f * fade_out(t - 0.05f, 0.6f) : 0.0f;
    return clink + whistle;
}
