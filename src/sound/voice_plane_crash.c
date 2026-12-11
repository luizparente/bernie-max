/*
 * voice_plane_crash.[ch] - SOUND_PLANE_CRASH: a bird hits the plane: a heavy thump and crunch, a twanging wing, the engine coughing and sputtering out as it tumbles away.
 */
#include "sound/voice_plane_crash.h"

#include <math.h>

#include "sound/synth.h"

float voice_plane_crash(Chip *chip, float t)
{
    const float thump = sine(chip, 0, 40.0f + 90.0f * expf(-t / 0.06f)) * expf(-t / 0.16f);
    const float crunch = noise(chip, 0, 7000.0f) * expf(-t / 0.05f) + noise(chip, 1, 2600.0f) * expf(-t / 0.12f) * 0.5f;
    /* The wing flexing: a pulse that bends down with a deep wobble. */
    const float bend = 480.0f * expf(-t / 0.35f) + 90.0f;
    const float twang = pulse(chip, 1, bend * (1.0f + 0.07f * sinf(TAU * 17.0f * t)), 0.25f) * fade_in(t, 0.003f) * expf(-t / 0.22f);
    /* The engine: coughs that thin out and die. */
    float sputter = 0.0f;
    static const float k_pops[4] = { 0.20f, 0.34f, 0.50f, 0.72f };
    for (int i = 0; i < 4; i++) {
        if (t > k_pops[i]) {
            sputter += noise(chip, 2, 4200.0f) * expf(-(t - k_pops[i]) / 0.03f) * (0.65f - 0.13f * (float)i);
        }
    }
    /* The tumble: a long falling whistle under it all. */
    const float whistle = sine(chip, 2, 1250.0f * expf(-t / 0.55f) + 190.0f) * 0.16f * fade_in(t, 0.1f) * fade_out(t, 0.95f);
    return fade_in(t, 0.001f) * (0.9f * thump + 0.5f * crunch + 0.45f * twang + sputter + whistle);
}
