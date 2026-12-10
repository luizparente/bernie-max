/*
 * voice_gull_screech.[ch] - SOUND_GULL_SCREECH: a gull sees him: a harsh, laughing 'kee-ah-ah' of three falling squawks.
 */
#include "sound/voice_gull_screech.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_gull_screech(Chip *chip, float t)
{
    const float beat = fmodf(t, 0.14f);
    const float freq = (2300.0f - 900.0f * fminf(t / 0.45f, 1.0f)) * (1.0f - 0.22f * beat / 0.14f) * (1.0f + 0.03f * sinf(TAU * 40.0f * t));
    const float gate = fade_in(beat, 0.01f) * fade_out(0.14f - beat, 0.02f) * fade_out(t, 0.5f);
    return (saw(chip, 0, freq) * 0.5f + pulse(chip, 1, freq * 2.0f, 0.3f) * 0.2f + noise(chip, 0, 7000.0f) * 0.15f) * gate;
}
