/*
 * voice_cannon_pop.[ch] - SOUND_CANNON_POP: a disc or swirl meets a foe or the end of its flight: a peppermint 'crackle-pop', like pop rocks.
 */
#include "sound/voice_cannon_pop.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cannon_pop(Chip *chip, float t)
{
    const float pop = sinf(TAU * (700.0f - 3000.0f * minf(t, 0.04f)) * t) * fade_in(t, 0.001f) * expf(-t / 0.035f);
    float crackle = 0.0f;
    for (int i = 0; i < 5; i++) {
        const float s = t - 0.03f - 0.04f * (float)i;
        crackle += s > 0.0f ? noise(chip, 0, (float)SYNTH_RATE / (2.0f + (float)i)) * expf(-s / 0.006f) * 0.5f : 0.0f;
    }
    return pop + crackle;
}
