/*
 * voice_toad_hit.[ch] - SOUND_TOAD_HIT: the toad is thrown: a great croak that tumbles away, bubbles after it.
 */
#include "sound/voice_toad_hit.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_toad_hit(Chip *chip, float t)
{
    const float f = 260.0f * expf(-2.4f * t) + 60.0f;
    const float croak = (pulse(chip, 0, f, 0.35f) * 0.36f + sine(chip, 1, f * 2.0f) * 0.24f) * (0.55f + 0.45f * pulse_at(21.0f, t, 0.5f));
    const float bubbles = sinf(TAU * (500.0f + 1400.0f * fmodf(t, 0.09f)) * t) * 0.18f * expf(-fmodf(t, 0.09f) / 0.02f) * fade_in(t, 0.2f);
    return (croak + bubbles) * fade_in(t, 0.004f) * fade_out(t, 0.6f);
}
