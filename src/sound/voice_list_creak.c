/*
 * voice_list_creak.[ch] - SOUND_LIST_CREAK: the ship groans as it settles on the ice: a long, low wooden creak with a slow wobble and a faint far crack
 */
#include "sound/voice_list_creak.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_list_creak(Chip *chip, float t)
{
    const float wobble = 1.0f + 0.35f * sinf(TAU * 5.0f * t);
    const float pitch = 74.0f + 38.0f * sinf(TAU * 0.9f * t) + 24.0f * sinf(TAU * 2.3f * t);
    const float groan = (saw(chip, 0, pitch) * 0.4f + pulse(chip, 1, pitch * 2.01f, 0.3f) * 0.18f) * wobble;
    const float rasp = noise(chip, 0, 900.0f) * 0.14f * (0.5f + 0.5f * sinf(TAU * 7.0f * t));
    const float crack = t > 0.7f ? noise(chip, 1, 7000.0f) * 0.4f * expf(-(t - 0.7f) / 0.03f) : 0.0f;
    return (groan + rasp) * fade_in(t, 0.12f) * fade_out(t, 1.1f) + crack;
}
