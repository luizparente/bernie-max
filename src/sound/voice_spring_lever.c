/*
 * voice_spring_lever.[ch] - SOUND_SPRING_LEVER: a bathhouse lever is thrown: a wooden clack, then water gurgling off through its new pipe.
 */
#include "sound/voice_spring_lever.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_spring_lever(Chip *chip, float t)
{
    const float clack = (sinf(TAU * 610.0f * t) * 0.4f + noise(chip, 0, 3500.0f) * 0.4f) * expf(-t / 0.018f);
    const float since = fmodf(t, 0.085f);
    const float gurgle = sinf(TAU * (240.0f + 1600.0f * since) * t) * 0.34f * expf(-since / 0.03f) * fade_in(t, 0.12f) * fade_out(t, 0.45f);
    return (clack + gurgle) * fade_in(t, 0.001f) * fade_out(t, 0.45f);
}
