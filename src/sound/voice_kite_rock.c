/*
 * voice_kite_rock.[ch] - SOUND_KITE_ROCK: a kite scout rocks before it drops its bomb: the kite's frame creaks and the cloth rustles
 */
#include "sound/voice_kite_rock.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_kite_rock(Chip *chip, float t)
{
    const float sway = 0.5f + 0.5f * sinf(TAU * 6.0f * t);
    const float creak = pulse(chip, 0, 190.0f + 60.0f * sway, 0.3f) * 0.18f * sway;
    return (creak + noise(chip, 0, 1100.0f) * 0.25f * (0.4f + 0.6f * sway)) * fade_in(t, 0.03f) * fade_out(t, 0.5f);
}
