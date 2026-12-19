/*
 * voice_scuttler_tremble.[ch] - SOUND_SCUTTLER_TREMBLE: the snow over a buried crab heaves: a low grinding rumble with small ice crackles
 */
#include "sound/voice_scuttler_tremble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_scuttler_tremble(Chip *chip, float t)
{
    const float rumble = sinf(TAU * (52.0f + 8.0f * sinf(TAU * 9.0f * t)) * t) * 0.34f * (0.6f + 0.4f * sinf(TAU * 14.0f * t));
    const float grit = noise(chip, 0, 1500.0f) * 0.22f * (0.5f + 0.5f * sinf(TAU * 23.0f * t));
    const float crackle = noise(chip, 1, 6000.0f) * (((int)(t * 90.0f) % 7) == 0 ? 0.3f : 0.0f);
    return (rumble + grit + crackle) * fade_in(t, 0.08f) * fade_out(t, 0.5f);
}
