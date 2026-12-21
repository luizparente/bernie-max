/*
 * voice_harpoon_stick.[ch] - SOUND_HARPOON_STICK: the harpoon bites into the ice: a sharp crack, a dull thunk, the shaft ringing
 */
#include "sound/voice_harpoon_stick.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_harpoon_stick(Chip *chip, float t)
{
    const float crack = noise(chip, 0, 6500.0f) * 0.34f * expf(-t * 70.0f);
    const float thunk = (noise(chip, 1, 700.0f) * 0.22f + sinf(TAU * 110.0f * t) * 0.34f) * expf(-t * 26.0f);
    const float ring = sinf(TAU * 1240.0f * t) * 0.1f * (0.7f + 0.3f * sinf(TAU * 44.0f * t)) * fade_out(t, 0.3f) * fade_in(t, 0.003f);
    return crack + thunk + ring;
}
