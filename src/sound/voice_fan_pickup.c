/*
 * voice_fan_pickup.[ch] - SOUND_FAN_PICKUP: he takes up the Silver Crane Fan: a silk flick opening and four high silver chimes on a rising breeze.
 */
#include "sound/voice_fan_pickup.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_fan_pickup(Chip *chip, float t)
{
    static const float k_notes[4] = { 1318.5f, 1568.0f, 1975.5f, 2637.0f };
    float chimes = 0.0f;
    for (int i = 0; i < 4; i++) {
        const float since = t - 0.09f - 0.11f * (float)i;
        if (since > 0.0f) {
            chimes += (sinf(TAU * k_notes[i] * since) * 0.24f + sinf(TAU * k_notes[i] * 2.76f * since) * 0.07f) * expf(-since / 0.2f);
        }
    }
    const float flick = noise(chip, 0, 7000.0f) * 0.35f * pulse_at(55.0f, t, 0.5f) * fade_out(t, 0.11f);
    const float breeze = noise(chip, 1, 2500.0f) * 0.09f * fade_in(t, 0.3f);
    return (chimes + flick + breeze) * fade_in(t, 0.002f) * fade_out(t, 0.85f);
}
