/*
 * voice_hag_cackle.[ch] - SOUND_HAG_CACKLE: "hee-hee-hee-heee!", each one higher
 */
#include "sound/voice_hag_cackle.h"

float voice_hag_cackle(Chip *chip, float t)
{
    const int ha = (int)(t / 0.17f);
    const float into = t - (float)ha * 0.17f;
    const float f = 560.0f + 62.0f * (float)ha - 900.0f * into * (ha < 5 ? 1.0f : 0.25f);
    const float voice = pulse(chip, 0, f, 0.25f) * 0.4f + saw(chip, 1, f * 2.01f) * 0.14f;
    const float gate = ha < 5 ? fade_in(into, 0.012f) * fade_out(into, 0.15f) : fade_out(into, 0.3f);
    return voice * gate * 1.8f;
}
