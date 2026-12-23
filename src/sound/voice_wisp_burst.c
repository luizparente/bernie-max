/*
 * voice_wisp_burst.[ch] - SOUND_WISP_BURST: the kettle blows: a sharp cone of steam bursts from the spout and the lid rattles.
 */
#include "sound/voice_wisp_burst.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_wisp_burst(Chip *chip, float t)
{
    chip->smooth += 0.55f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float jet = chip->smooth * 1.1f * fade_in(t, 0.008f) * expf(-t / 0.22f);
    const float boom = sinf(TAU * (90.0f + 200.0f * expf(-18.0f * t)) * t) * 0.35f * expf(-t / 0.09f);
    const float rattle = (sinf(TAU * 1760.0f * t) * 0.2f + sinf(TAU * 2489.0f * t) * 0.14f) * pulse_at(15.0f, t, 0.2f) * fade_out(t, 0.5f);
    return (jet + boom + rattle) * fade_out(t, 0.6f);
}
