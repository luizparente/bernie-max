/*
 * voice_halls_crumble.[ch] - SOUND_HALLS_CRUMBLE: a crumbling ledge of ice gives way: a creak, then pieces falling
 */
#include "sound/voice_halls_crumble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_halls_crumble(Chip *chip, float t)
{
    const float creak = sinf(TAU * (300.0f - 240.0f * t) * t) * 0.16f * fade_out(t, 0.3f);
    const float bits = noise(chip, 0, 5000.0f - 3500.0f * t) * 0.3f * fade_in(t, 0.08f) * fade_out(t, 0.55f) * (0.3f + 0.7f * pulse_at(21.0f, t, 0.35f));
    return creak + bits;
}
