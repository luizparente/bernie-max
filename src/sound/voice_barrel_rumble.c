/*
 * voice_barrel_rumble.[ch] - SOUND_BARREL_RUMBLE: cargo is coming loose up the deck: a low rolling rumble of hollow wood that swells, with the clack of staves
 */
#include "sound/voice_barrel_rumble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_barrel_rumble(Chip *chip, float t)
{
    const float grow = fade_in(t, 0.9f);
    const float roll = noise(chip, 0, 320.0f) * 0.5f * (0.6f + 0.4f * sinf(TAU * 13.0f * t)) + sinf(TAU * 55.0f * t) * 0.35f;
    const float clack = noise(chip, 1, 2200.0f) * 0.25f * (0.5f + 0.5f * sinf(TAU * 6.0f * t));
    return (roll + clack) * grow * fade_out(t, 1.3f) * 1.5f;
}
