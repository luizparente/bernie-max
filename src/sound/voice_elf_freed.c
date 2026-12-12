/*
 * voice_elf_freed.[ch] - SOUND_ELF_FREED: a locked elf is free: the crate bursts and a squeaky 'yay!' glides up.
 */
#include "sound/voice_elf_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_elf_freed(Chip *chip, float t)
{
    const float u = t / 0.5f;
    return sinf(TAU * (700.0f + 900.0f * u) * t) * 0.5f * (0.7f + 0.3f * sinf(TAU * 9.0f * t)) * fade_out(t, 0.5f) + noise(chip, 0, 4000.0f) * 0.4f * expf(-t / 0.05f);
}
