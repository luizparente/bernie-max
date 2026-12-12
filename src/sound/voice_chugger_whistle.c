/*
 * voice_chugger_whistle.[ch] - SOUND_CHUGGER_WHISTLE: a toy locomotive whistles before it charges: a two-tone 'toot-toooot' with steam.
 */
#include "sound/voice_chugger_whistle.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_chugger_whistle(Chip *chip, float t)
{
    const bool on = t < 0.28f || (t > 0.34f && t < 0.68f);
    const float vibrato = 1.0f + 0.01f * sinf(TAU * 6.0f * t);
    const float tone = on ? (sinf(TAU * 880.0f * vibrato * t) + sinf(TAU * 1108.0f * vibrato * t)) * 0.3f : 0.0f;
    return (tone + noise(chip, 0, 7000.0f) * 0.12f) * fade_in(t, 0.02f) * fade_out(t, 0.7f);
}
