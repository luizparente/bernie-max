/*
 * voice_elf_cheer.[ch] - SOUND_ELF_CHEER: a freed elf hops for joy: a tiny squeak.
 */
#include "sound/voice_elf_cheer.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_elf_cheer(Chip *chip, float t)
{
    (void)chip;
    const float u = t / 0.18f;
    return sinf(TAU * (1500.0f + 600.0f * u) * t) * 0.4f * fade_out(t, 0.18f);
}
