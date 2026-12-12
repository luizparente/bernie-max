/*
 * voice_sniper_crumble.[ch] - SOUND_SNIPER_CRUMBLE: a gingerbread soldier is struck and falls to crumbs: a brittle 'crack' and a cascade of crunchy bits.
 */
#include "sound/voice_sniper_crumble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sniper_crumble(Chip *chip, float t)
{
    chip->smooth += 0.55f * (noise(chip, 0, (float)SYNTH_RATE / 6.0f) - chip->smooth);
    const float crack = noise(chip, 1, (float)SYNTH_RATE / 4.0f) * expf(-t / 0.015f);
    const float bits = chip->smooth * ((sinf(TAU * 45.0f * t) > 0.2f) ? 1.0f : 0.15f) * fade_in(t, 0.01f) * expf(-t / 0.18f);
    return crack * 0.9f + bits * 0.7f;
}
