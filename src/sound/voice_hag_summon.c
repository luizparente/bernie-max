/*
 * voice_hag_summon.[ch] - SOUND_HAG_SUMMON: she calls the dead: a dark chord climbing
 */
#include "sound/voice_hag_summon.h"

#include <math.h>

#include "core/mathutil.h"

float voice_hag_summon(Chip *chip, float t)
{
    const float bend = 1.0f + 0.5f * clampf(t / 1.2f, 0.0f, 1.0f);
    const float chord = saw(chip, 0, 110.0f * bend) * 0.25f + saw(chip, 1, 130.8f * bend) * 0.2f + pulse(chip, 2, 155.6f * bend, 0.25f) * 0.18f;
    return chord * (0.75f + 0.25f * sinf(TAU * 11.0f * t)) * fade_in(t, 0.35f) * fade_out(t, 1.25f) * 1.8f;
}
