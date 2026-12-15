/*
 * voice_ledge_crumble.[ch] - SOUND_LEDGE_CRUMBLE: a crumbling ice ledge gives way: a crunch of cracking ice and a low rumble of falling pieces
 */
#include "sound/voice_ledge_crumble.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_ledge_crumble(Chip *chip, float t)
{
    const float crunch = noise(chip, 0, 2600.0f) * 0.55f * (0.55f + 0.45f * sinf(TAU * 27.0f * t)) * expf(-t / 0.22f);
    return crunch + sinf(TAU * 70.0f * t) * 0.4f * expf(-t / 0.18f) + noise(chip, 1, 9000.0f) * 0.2f * expf(-t / 0.03f);
}
