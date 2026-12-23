/*
 * voice_ghost_hit.[ch] - SOUND_GHOST_HIT: the spirit is popped: a fluttering whistle falling away
 */
#include "sound/voice_ghost_hit.h"

#include <math.h>

#include "core/mathutil.h"

float voice_ghost_hit(Chip *chip, float t)
{
    const float f = 980.0f - 760.0f * clampf(t / 0.45f, 0.0f, 1.0f);
    const float flutter = 0.55f + 0.45f * sinf(TAU * 26.0f * t);
    return (sine(chip, 0, f) * 0.8f * flutter + noise(chip, 0, 5000.0f) * 0.2f * fade_out(t, 0.08f)) * fade_out(t, 0.5f);
}
