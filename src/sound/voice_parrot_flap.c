/*
 * voice_parrot_flap.[ch] - SOUND_PARROT_FLAP: a ghost parrot beats its wings: a soft airy flutter
 */
#include "sound/voice_parrot_flap.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_parrot_flap(Chip *chip, float t)
{
    return noise(chip, 0, 1800.0f) * 0.5f * (0.5f + 0.5f * sinf(TAU * 22.0f * t)) * fade_in(t, 0.01f) * fade_out(t, 0.16f);
}
