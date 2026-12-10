/*
 * voice_sealion_snore.[ch] - SOUND_SEALION_SNORE: a sleeping sealion: a long, wet, rumbling breath out.
 */
#include "sound/voice_sealion_snore.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_sealion_snore(Chip *chip, float t)
{
    chip->smooth += 0.06f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float swell = sinf(3.14159265f * fminf(t / 0.9f, 1.0f));
    const float rumble = saw(chip, 0, 55.0f + 8.0f * sinf(TAU * 5.0f * t)) * 0.35f;
    return (chip->smooth * 3.0f + rumble) * swell * swell;
}
