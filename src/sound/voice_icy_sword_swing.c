/*
 * voice_icy_sword_swing.[ch] - SOUND_ICY_SWORD_SWING: the Icy Sword cut through the air (see the header).
 */
#include "sound/voice_icy_sword_swing.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_icy_sword_swing(Chip *chip, float t)
{
    chip->smooth += 0.35f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float whoosh = (chip->smooth * 1.8f) * fade_in(t, 0.02f) * fade_out(t, 0.22f);
    const float shing = sinf(TAU * (1500.0f + 4200.0f * t / 0.2f) * t) * 0.35f * fade_in(t, 0.01f) * fade_out(t, 0.2f) +
                        sinf(TAU * (3100.0f + 5200.0f * t / 0.2f) * t) * 0.16f * fade_in(t, 0.012f) * fade_out(t, 0.18f);
    return whoosh + shing;
}
