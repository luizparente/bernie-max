/*
 * voice_deckhand_freed.[ch] - SOUND_DECKHAND_FREED: a deckhand breaks out of the net: ice and rope bursting and a hearty low "hoy" horn
 */
#include "sound/voice_deckhand_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_deckhand_freed(Chip *chip, float t)
{
    const float burst = noise(chip, 0, 9000.0f) * 0.5f * expf(-t / 0.08f) + noise(chip, 1, 3500.0f) * 0.25f * expf(-t / 0.2f);
    const float horn = t > 0.1f ? (sinf(TAU * 196.0f * t) * 0.3f + sinf(TAU * 294.0f * t) * 0.22f) * fade_in(t - 0.1f, 0.04f) * fade_out(t, 0.8f) : 0.0f;
    return burst + horn;
}
