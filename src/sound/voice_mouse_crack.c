/*
 * voice_mouse_crack.[ch] - SOUND_MOUSE_CRACK: a clock-mouse's glass case cracks: a sharp tick of glass and a worried squeak
 */
#include "sound/voice_mouse_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_mouse_crack(Chip *chip, float t)
{
    const float glass = (noise(chip, 0, 11000.0f) * 0.24f + sinf(TAU * 4100.0f * t) * 0.18f) * expf(-t / 0.02f);
    const float u = t - 0.11f;
    const float squeak = u > 0.0f ? sinf(TAU * (2100.0f * u + 2600.0f * u * u)) * 0.22f * expf(-u / 0.08f) * fade_in(u, 0.008f) : 0.0f;
    return (glass + squeak) * fade_out(t, 0.3f);
}
