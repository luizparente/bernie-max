/*
 * voice_sniper_fire.[ch] - SOUND_SNIPER_FIRE: an Icing Sniper lobs a blob: a soft pneumatic 'thwump' as the icing bag is squeezed, with a wet 'pfft' of air.
 */
#include "sound/voice_sniper_fire.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sniper_fire(Chip *chip, float t)
{
    chip->smooth += 0.2f * (noise(chip, 0, (float)SYNTH_RATE / 3.0f) - chip->smooth);
    const float thwump = sinf(TAU * (210.0f - 380.0f * minf(t, 0.1f)) * t) * fade_in(t, 0.003f) * expf(-t / 0.07f);
    const float pfft = chip->smooth * expf(-t / 0.05f) * 0.6f;
    return thwump + pfft;
}
