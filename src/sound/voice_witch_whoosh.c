/*
 * voice_witch_whoosh.[ch] - SOUND_WITCH_WHOOSH: the witch flies by on her broom: a rush of air that swells and passes, with a glitter of magic in it.
 */
#include "sound/voice_witch_whoosh.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_witch_whoosh(Chip *chip, float t)
{
    /* One pass: it swells to the middle and goes (a bell), the pitch of the air falling as she goes by. */
    const float bell = sinf(3.14159265f * minf(t / 0.9f, 1.0f));
    const float body = bell * bell;
    chip->smooth += (0.05f + 0.10f * body) * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float air = chip->smooth * 3.2f * body;
    /* The magic: bell-like glints sliding up as it comes and down as it leaves, trembling. */
    const float glint_freq = (t < 0.4f ? 900.0f + 1400.0f * t / 0.4f : 2300.0f - 1500.0f * (t - 0.4f) / 0.5f);
    const float glint = sine(chip, 0, glint_freq) * 0.22f * body * (0.6f + 0.4f * sinf(TAU * 19.0f * t))
                      + sine(chip, 1, glint_freq * 1.5f) * 0.09f * body;
    return fade_in(t, 0.02f) * fade_out(t, 0.95f) * (air + glint);
}
