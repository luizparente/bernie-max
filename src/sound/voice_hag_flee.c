/*
 * voice_hag_flee.[ch] - SOUND_HAG_FLEE: off she goes, laughing into the distance
 */
#include "sound/voice_hag_flee.h"

float voice_hag_flee(Chip *chip, float t)
{
    const int ha = (int)(t / 0.14f);
    const float into = t - (float)ha * 0.14f;
    const float away = fade_out(t, 1.05f);
    const float voice = pulse(chip, 0, 760.0f + 30.0f * (float)ha - 800.0f * into, 0.25f) * 0.45f * fade_out(into, 0.12f);
    return (voice + noise(chip, 0, 2600.0f) * 0.2f * fade_in(t, 0.3f)) * away * 1.8f;
}
