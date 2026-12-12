/*
 * voice_cannon_disc.[ch] - SOUND_CANNON_DISC: the cannon fires its disc: a bright 'pop-whirr', a candy cork pop and a short spinning whistle.
 */
#include "sound/voice_cannon_disc.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cannon_disc(Chip *chip, float t)
{
    const float pop = sinf(TAU * (420.0f - 1600.0f * minf(t, 0.05f)) * t) * fade_in(t, 0.002f) * expf(-t / 0.045f);
    const float whirr = sinf(TAU * (900.0f + 500.0f * t + 60.0f * sinf(TAU * 38.0f * t)) * t) * fade_in(t, 0.01f) * expf(-t / 0.12f) * 0.35f;
    return pop + whirr + noise(chip, 0, (float)SYNTH_RATE / 3.0f) * expf(-t / 0.008f) * 0.3f;
}
