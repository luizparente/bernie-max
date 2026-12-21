/*
 * voice_gate_slam.[ch] - SOUND_GATE_SLAM: a portcullis slams shut: a ringing iron crash and a deep boom
 */
#include "sound/voice_gate_slam.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_gate_slam(Chip *chip, float t)
{
    float out = noise(chip, 0, 5000.0f) * 0.5f * expf(-t / 0.05f) + sinf(TAU * (64.0f - 20.0f * t) * t) * 0.8f * expf(-t / 0.2f);
    out += (sinf(TAU * 880.0f * t) + 0.6f * sinf(TAU * 1330.0f * t) + 0.4f * sinf(TAU * 2210.0f * t)) * 0.12f * expf(-t / 0.22f);   /* the bars ring */
    return out;
}
