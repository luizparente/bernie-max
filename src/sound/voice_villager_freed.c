/*
 * voice_villager_freed.[ch] - SOUND_VILLAGER_FREED: the icing bursts and the gingerbread villager is free: a shattering pop and a squeaky, delighted 'wheee!' that glides up.
 */
#include "sound/voice_villager_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_villager_freed(Chip *chip, float t)
{
    const float pop = noise(chip, 0, (float)SYNTH_RATE / 3.0f) * expf(-t / 0.025f) * 0.7f;
    const float s = t - 0.05f;
    const float wheee = s > 0.0f ? sinf(TAU * (520.0f + 700.0f * minf(s / 0.22f, 1.0f) + 40.0f * sinf(TAU * 12.0f * s)) * s) * fade_in(s, 0.01f) * expf(-s / 0.28f) * 0.5f : 0.0f;
    return pop + wheee + sinf(TAU * 2349.0f * t) * expf(-t / 0.04f) * 0.15f;
}
