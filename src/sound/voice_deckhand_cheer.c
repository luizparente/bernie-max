/*
 * voice_deckhand_cheer.[ch] - SOUND_DECKHAND_CHEER: a freed deckhand cheers: two warm rising brass notes
 */
#include "sound/voice_deckhand_cheer.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_deckhand_cheer(Chip *chip, float t)
{
    const float f = t < 0.18f ? 262.0f : 392.0f;
    return (pulse(chip, 0, f, 0.3f) * 0.22f + sinf(TAU * f * 2.0f * t) * 0.1f) * fade_in(t, 0.02f) * fade_out(t, 0.4f);
}
