/*
 * voice_crusher_land.[ch] - SOUND_CRUSHER_LAND: a Crusher's point comes down: a heavy 'thud' with a ringing crack of candy and a rumble that runs away along the street.
 */
#include "sound/voice_crusher_land.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_crusher_land(Chip *chip, float t)
{
    chip->smooth += 0.07f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float thud = sinf(TAU * (95.0f - 60.0f * minf(t / 0.2f, 1.0f)) * t) * fade_in(t, 0.002f) * expf(-t / 0.13f);
    const float ring = sinf(TAU * 1180.0f * t) * expf(-t / 0.05f) * 0.3f + sinf(TAU * 2810.0f * t) * expf(-t / 0.03f) * 0.14f;
    const float rumble = chip->smooth * 1.6f * fade_in(t, 0.02f) * expf(-t / 0.28f);
    return thud + ring + rumble;
}
