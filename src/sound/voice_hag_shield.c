/*
 * voice_hag_shield.[ch] - SOUND_HAG_SHIELD: the blow glances off her ward
 */
#include "sound/voice_hag_shield.h"

float voice_hag_shield(Chip *chip, float t)
{
    return (sine(chip, 0, 1870.0f) * 0.55f + sine(chip, 1, 2630.0f) * 0.35f) * fade_out(t, 0.25f);
}
