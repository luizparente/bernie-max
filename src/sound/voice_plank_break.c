/*
 * voice_plank_break.[ch] - SOUND_PLANK_BREAK: the planks give way: bamboo snapping, hollow poles knocking as they fall.
 */
#include "sound/voice_plank_break.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_plank_break(Chip *chip, float t)
{
    const float snap = noise(chip, 0, 2600.0f) * 0.55f * expf(-t / 0.035f);
    float knocks = 0.0f;
    static const float k_at[3] = { 0.06f, 0.15f, 0.27f }, k_hz[3] = { 520.0f, 390.0f, 310.0f };
    for (int i = 0; i < 3; i++) {
        if (t > k_at[i]) {
            const float since = t - k_at[i];
            knocks += (sinf(TAU * k_hz[i] * since) * 0.34f + sinf(TAU * k_hz[i] * 2.6f * since) * 0.12f) * expf(-since / 0.04f);
        }
    }
    return (snap + knocks) * fade_in(t, 0.001f) * fade_out(t, 0.45f);
}
