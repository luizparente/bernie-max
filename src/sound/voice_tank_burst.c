/*
 * voice_tank_burst.[ch] - SOUND_TANK_BURST: a shell bursts on the street: a thick sugary 'crump' with a scatter of sticky bits.
 */
#include "sound/voice_tank_burst.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_tank_burst(Chip *chip, float t)
{
    chip->smooth += 0.12f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float crump = sinf(TAU * (120.0f - 70.0f * minf(t / 0.15f, 1.0f)) * t) * fade_in(t, 0.002f) * expf(-t / 0.1f);
    const float spray = chip->smooth * 1.2f * expf(-t / 0.14f) + noise(chip, 1, (float)SYNTH_RATE / 6.0f) * expf(-t / 0.03f) * 0.4f;
    return crump + spray * 0.9f;
}
