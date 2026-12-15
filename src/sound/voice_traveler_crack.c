/*
 * voice_traveler_crack.[ch] - SOUND_TRAVELER_CRACK: the ice round a frozen traveler cracks: a long creak and a sharp crack
 */
#include "sound/voice_traveler_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_traveler_crack(Chip *chip, float t)
{
    const float creak = noise(chip, 0, 1800.0f) * 0.25f * fade_out(t, 0.35f);
    const float crack = t > 0.2f ? noise(chip, 1, 8000.0f) * 0.6f * expf(-(t - 0.2f) / 0.04f) : 0.0f;
    return creak + crack + sinf(TAU * 980.0f * t) * 0.12f * fade_out(t, 0.5f);
}
