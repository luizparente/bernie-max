/*
 * voice_dedication_bell.[ch] - SOUND_DEDICATION_BELL: one soft, warm bell
 */
#include "sound/voice_dedication_bell.h"

float voice_dedication_bell(Chip *chip, float t)
{
    const float tone = sine(chip, 0, 392.0f) * 0.55f + sine(chip, 1, 784.0f) * 0.22f + sine(chip, 2, 1175.0f) * 0.1f;
    return tone * fade_in(t, 0.04f) * fade_out(t, 2.0f) * 1.4f;
}
