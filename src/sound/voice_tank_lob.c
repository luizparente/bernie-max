/*
 * voice_tank_lob.[ch] - SOUND_TANK_LOB: the Cannon Tank lobs a shell: a deep 'thoomp' of the barrel with a rising whistle of the shell going up.
 */
#include "sound/voice_tank_lob.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_tank_lob(Chip *chip, float t)
{
    chip->smooth += 0.08f * (noise(chip, 0, (float)SYNTH_RATE / 3.0f) - chip->smooth);
    const float thoomp = sinf(TAU * (95.0f - 55.0f * minf(t / 0.2f, 1.0f)) * t) * fade_in(t, 0.002f) * expf(-t / 0.16f);
    const float blast = chip->smooth * 1.4f * expf(-t / 0.06f);
    const float whistle = sinf(TAU * (500.0f + 900.0f * minf(t / 0.5f, 1.0f)) * t) * fade_in(t, 0.04f) * expf(-t / 0.4f) * 0.14f;
    return thoomp + blast + whistle;
}
