/*
 * voice_valve_turn.[ch] - SOUND_VALVE_TURN: a valve wheel is spun: squeaks that wind round, a clank of its chain and a closing hiss.
 */
#include "sound/voice_valve_turn.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_valve_turn(Chip *chip, float t)
{
    const float u = t / 0.7f;
    const float squeak = sinf(TAU * (900.0f + 500.0f * sinf(TAU * 3.0f * t)) * t) * 0.25f * (0.5f + 0.5f * sinf(TAU * 7.0f * t));
    const float hiss = noise(chip, 0, 6000.0f) * 0.3f * u * u;
    return (squeak + hiss + sinf(TAU * 150.0f * t) * expf(-t / 0.05f) * 0.5f) * fade_in(t, 0.01f) * fade_out(t, 0.7f);
}
