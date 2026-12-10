/*
 * voice_gull_peck.[ch] - SOUND_GULL_PECK: a gull's beak jabs: a hard 'tok' and a cut-off squawk.
 */
#include "sound/voice_gull_peck.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_gull_peck(Chip *chip, float t)
{
    const float tok = pulse(chip, 0, 900.0f * expf(-16.0f * t) + 260.0f, 0.5f) * expf(-t / 0.03f);
    const float squawk = (t > 0.04f) ? saw(chip, 1, 1500.0f - 700.0f * (t - 0.04f)) * 0.35f * fade_in(t - 0.04f, 0.004f) * fade_out(t, 0.16f) : 0.0f;
    return tok * 0.9f + squawk + noise(chip, 0, 6000.0f) * 0.2f * expf(-t / 0.012f);
}
