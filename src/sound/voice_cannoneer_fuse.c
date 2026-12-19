/*
 * voice_cannoneer_fuse.[ch] - SOUND_CANNONEER_FUSE: the frozen gunner lights the fuse: a hissing, spitting sizzle that quickens
 */
#include "sound/voice_cannoneer_fuse.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cannoneer_fuse(Chip *chip, float t)
{
    const float quick = 1.0f + 2.0f * t;
    const float hiss = noise(chip, 0, 9000.0f) * 0.35f * (0.6f + 0.4f * sinf(TAU * 30.0f * quick * t));
    const float spit = noise(chip, 1, 2500.0f) * 0.3f * (0.5f + 0.5f * sinf(TAU * 11.0f * quick * t));
    return (hiss + spit) * fade_in(t, 0.03f) * (0.5f + 0.7f * t / 0.75f) * fade_out(t, 0.78f);
}
