/*
 * voice_ghost_moan.[ch] - SOUND_GHOST_MOAN: a far "ooOOoo" that swells and wavers
 */
#include "sound/voice_ghost_moan.h"

#include <math.h>

#include "core/mathutil.h"

float voice_ghost_moan(Chip *chip, float t)
{
    const float f = 320.0f + 70.0f * sinf(3.14159265f * clampf(t / 1.1f, 0.0f, 1.0f)) + 9.0f * sinf(TAU * 5.5f * t);
    const float voice = sine(chip, 0, f) * 0.6f + sine(chip, 1, f * 1.5f) * 0.22f;
    return voice * fade_in(t, 0.35f) * fade_out(t, 1.1f) * 1.5f;
}
