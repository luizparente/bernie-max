/*
 * voice_elves_freed.[ch] - SOUND_ELVES_FREED: the last elf is free: jingle bells and a toy xylophone run.
 */
#include "sound/voice_elves_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_elves_freed(Chip *chip, float t)
{
    static const float notes[6] = { 784.0f, 988.0f, 1175.0f, 1568.0f, 1976.0f, 2349.0f };
    float sum = 0.0f;
    for (int k = 0; k < 6; k++) {
        const float local = t - (float)k * 0.1f;
        sum += local > 0.0f ? sinf(TAU * notes[k] * local) * expf(-local / 0.25f) * 0.35f : 0.0f;
    }
    return sum + noise(chip, 0, 9000.0f) * 0.12f * (sinf(TAU * 28.0f * t) > 0.5f ? 1.0f : 0.0f) * fade_out(t, 1.0f);
}
