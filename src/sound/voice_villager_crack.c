/*
 * voice_villager_crack.[ch] - SOUND_VILLAGER_CRACK: the icing round a villager cracks under the swirl: a brittle, glassy 'ksshk-tink' as the sugar splits.
 */
#include "sound/voice_villager_crack.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_villager_crack(Chip *chip, float t)
{
    chip->smooth += 0.5f * (noise(chip, 0, (float)SYNTH_RATE / 5.0f) - chip->smooth);
    const float crack = noise(chip, 1, (float)SYNTH_RATE / 4.0f) * expf(-t / 0.02f) * ((sinf(TAU * 55.0f * t) > -0.2f) ? 1.0f : 0.3f);
    const float tink = sinf(TAU * 2640.0f * t) * expf(-t / 0.05f) * 0.3f + sinf(TAU * 3960.0f * t) * expf(-t / 0.03f) * 0.15f;
    return crack * 0.7f + chip->smooth * 0.5f * expf(-t / 0.12f) + tink;
}
