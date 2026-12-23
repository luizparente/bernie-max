/*
 * voice_wisp_whistle.[ch] - SOUND_WISP_WHISTLE: a Kettle Wisp is about to blow: its whistle rises for the whole warning, the lid starting to chatter.
 */
#include "sound/voice_wisp_whistle.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_wisp_whistle(Chip *chip, float t)
{
    const float u = t / 0.5f;
    const float f = 1100.0f + 1500.0f * u * u + 25.0f * sinf(TAU * 24.0f * t);
    const float whistle = sine(chip, 0, f) * 0.5f + sine(chip, 1, f * 1.012f) * 0.25f;
    const float breath = noise(chip, 0, 9000.0f) * 0.1f;
    const float lid = pulse_at(19.0f, t, 0.12f) * noise(chip, 1, 4000.0f) * 0.2f * u;
    return ((whistle + breath) * (0.35f + 0.65f * u) + lid) * fade_in(t, 0.04f) * fade_out(t, 0.5f);
}
