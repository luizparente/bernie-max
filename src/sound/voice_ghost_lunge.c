/*
 * voice_ghost_lunge.[ch] - SOUND_GHOST_LUNGE: it rushes him: a rising shriek of air
 */
#include "sound/voice_ghost_lunge.h"

#include "core/mathutil.h"

float voice_ghost_lunge(Chip *chip, float t)
{
    const float f = 300.0f + 700.0f * clampf(t / 0.4f, 0.0f, 1.0f);
    return (sine(chip, 0, f) * 0.55f + noise(chip, 0, f * 7.0f) * 0.25f) * fade_in(t, 0.08f) * fade_out(t, 0.45f) * 1.4f;
}
