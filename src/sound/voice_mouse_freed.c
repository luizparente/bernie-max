/*
 * voice_mouse_freed.[ch] - SOUND_MOUSE_FREED: the case shatters and the mouse squeaks for joy, twice
 */
#include "sound/voice_mouse_freed.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_mouse_freed(Chip *chip, float t)
{
    const float shatter = noise(chip, 0, 9000.0f) * 0.3f * expf(-t / 0.07f) + (sinf(TAU * 3300.0f * t) + sinf(TAU * 4700.0f * t)) * 0.07f * expf(-t / 0.12f);
    float squeak = 0.0f;
    for (int i = 0; i < 2; i++) {
        const float u = t - 0.18f - 0.14f * (float)i;
        if (u > 0.0f) {
            squeak += sinf(TAU * ((1900.0f + 350.0f * (float)i) * u + 4200.0f * u * u)) * 0.24f * expf(-u / 0.05f) * fade_in(u, 0.006f);
        }
    }
    return (shatter + squeak) * fade_in(t, 0.002f) * fade_out(t, 0.55f);
}
