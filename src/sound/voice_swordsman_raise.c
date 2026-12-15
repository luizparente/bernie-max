/*
 * voice_swordsman_raise.[ch] - SOUND_SWORDSMAN_RAISE: a Bone Swordsman raises its sword: a scrape of rusted steel climbing, and a thin ring
 */
#include "sound/voice_swordsman_raise.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_swordsman_raise(Chip *chip, float t)
{
    const float scrape = noise(chip, 0, 4200.0f) * 0.35f * fade_in(t, 0.05f) * fade_out(t, 0.4f);
    return scrape + sinf(TAU * (1500.0f + 900.0f * t) * t) * 0.22f * fade_in(t, 0.2f) * fade_out(t, 0.4f);
}
