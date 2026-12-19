/*
 * voice_cannoneer_hurt.[ch] - SOUND_CANNONEER_HURT: a Frozen Cannoneer is hit once and reels: the ice on him cracks and a muffled grunt rings out of it
 */
#include "sound/voice_cannoneer_hurt.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cannoneer_hurt(Chip *chip, float t)
{
    const float crack = noise(chip, 0, 8500.0f) * 0.5f * expf(-t / 0.04f) + noise(chip, 1, 3000.0f) * 0.25f * expf(-t / 0.15f);
    const float grunt = (saw(chip, 0, 120.0f - 40.0f * t) * 0.3f) * fade_in(t, 0.01f) * expf(-t / 0.2f);
    return crack + grunt;
}
