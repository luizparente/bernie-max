/*
 * voice_plane_start.[ch] - SOUND_PLANE_START: the engine catching as the flight begins.
 */
#include "sound/voice_plane_start.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_plane_start(Chip *chip, float t)
{
    const float rate = 4.0f + 22.0f * minf(t / 0.7f, 1.0f);                  /* the coughs speed up into a steady beat */
    const float cough = fmaxf(0.0f, sinf(TAU * rate * t));
    const float base = 38.0f + 37.0f * powf(minf(t / 0.85f, 1.0f), 0.6f);    /* 38 Hz climbing to the idle's 75 */
    const float drone = saw(chip, 0, base) * 0.5f + pulse(chip, 1, base * 2.0f, 0.3f) * 0.25f;
    chip->smooth += 0.22f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float spray = chip->smooth * 1.6f * expf(-t / 0.18f);
    const float chug = 0.35f + 0.65f * cough;
    return fade_in(t, 0.01f) * fade_out(t, 1.0f) * (0.7f * drone * chug + 0.5f * spray) + 0.3f * sinf(TAU * 75.0f * t) * fade_in(t, 0.7f) * fade_out(t, 1.0f);
}
