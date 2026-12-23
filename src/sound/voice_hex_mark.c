/*
 * voice_hex_mark.[ch] - SOUND_HEX_MARK: a sour sting: a green star round his head
 */
#include "sound/voice_hex_mark.h"

float voice_hex_mark(Chip *chip, float t)
{
    const float f = t < 0.12f ? 466.2f : 329.6f;
    return (pulse(chip, 0, f, 0.25f) * 0.4f + pulse(chip, 1, f * 1.059f, 0.25f) * 0.3f) * fade_out(t, 0.4f) * 1.3f;
}
