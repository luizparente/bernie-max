/*
 * voice_gate_chain.[ch] - SOUND_GATE_CHAIN: a portcullis rises or drops on its chain: a quick ratchet of clanks that speeds up
 */
#include "sound/voice_gate_chain.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_gate_chain(Chip *chip, float t)
{
    float out = 0.0f;
    float at = 0.0f;
    float gap = 0.085f;
    while (at < t) {
        const float u = t - at;
        out += (noise(chip, 0, 3000.0f) * 0.3f + pulse(chip, 0, 760.0f, 0.4f) * 0.14f) * expf(-u / 0.018f);
        at += gap;
        gap *= 0.9f;
    }
    return out * fade_out(t, 0.55f);
}
