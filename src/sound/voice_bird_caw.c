/*
 * voice_bird_caw.[ch] - SOUND_BIRD_CAW: an evil bird sees the plane: a harsh, rattling crow's "kra-KRAAH" of two falling syllables.
 */
#include "sound/voice_bird_caw.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bird_caw(Chip *chip, float t)
{
    /* Two syllables: a short one, then a long one that starts higher. Each falls, and rattles (the growl is an amplitude chop at 70 Hz). */
    const bool second = t >= 0.20f;
    const float local = second ? t - 0.20f : t;
    const float span = second ? 0.34f : 0.17f;
    const float p = minf(local / span, 1.0f);
    const float freq = second ? 780.0f - 330.0f * p : 640.0f - 130.0f * p;
    const float rattle = 0.62f + 0.38f * (pulse_at(70.0f, t, 0.5f) * 0.5f + 0.5f);
    const float gate = second ? fade_in(local, 0.012f) * fade_out(local, span * 1.15f) : fade_in(local, 0.01f) * fade_out(local, span * 1.05f);
    const float voice = saw(chip, 0, freq) * 0.55f + pulse(chip, 1, freq * 1.5f, 0.2f) * 0.22f + noise(chip, 0, 6500.0f) * 0.22f;
    return voice * rattle * gate * (second ? 1.0f : 0.8f);
}
