/*
 * voice_parrot_dive.[ch] - SOUND_PARROT_DIVE: the ghost parrot swoops: a falling whoosh that rises again, with a thin keen riding it
 */
#include "sound/voice_parrot_dive.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_parrot_dive(Chip *chip, float t)
{
    const float arc = sinf(3.14159265f * minf(t / 0.85f, 1.0f));
    const float whoosh = noise(chip, 0, 1500.0f + 2200.0f * arc) * 0.35f * arc;
    const float keen = sinf(TAU * (1100.0f - 650.0f * arc) * t) * 0.13f * arc;
    return (whoosh + keen) * fade_in(t, 0.05f) * fade_out(t, 0.85f) * 1.4f;
}
