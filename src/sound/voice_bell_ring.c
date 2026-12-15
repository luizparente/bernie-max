/*
 * voice_bell_ring.[ch] - SOUND_BELL_RING: he rings the staff: a bright sleigh bell, a ding and a shimmer of jingles
 */
#include "sound/voice_bell_ring.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_bell_ring(Chip *chip, float t)
{
    const float ding = (sinf(TAU * 1760.0f * t) * 0.35f + sinf(TAU * 2349.0f * t) * 0.22f + sinf(TAU * 3520.0f * t) * 0.14f) * expf(-t / 0.28f);
    const float jingle = noise(chip, 0, 7000.0f) * 0.2f * (0.5f + 0.5f * sinf(TAU * 40.0f * t)) * expf(-t / 0.18f);
    return ding + jingle;
}
