/*
 * voice_crow_flap.[ch] - SOUND_CROW_FLAP: a crow beats its wings: a soft double flutter of feathers
 */
#include "sound/voice_crow_flap.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_crow_flap(Chip *chip, float t)
{
    const float beat = sinf(3.14159f * clampf(t / 0.1f, 0.0f, 1.0f)) + 0.7f * (t > 0.1f ? sinf(3.14159f * clampf((t - 0.1f) / 0.1f, 0.0f, 1.0f)) : 0.0f);
    return noise(chip, 0, 1500.0f) * 0.4f * beat * 0.6f;
}
