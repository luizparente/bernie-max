/*
 * voice_cuckoo.[ch] - SOUND_CUCKOO: a cuckoo clock beside a vent pops its bird as the hiss begins: a wooden tick, then a two-note 'cu-ckoo'.
 */
#include "sound/voice_cuckoo.h"

#include <math.h>

#include "core/mathutil.h"
#include "sound/synth.h"

float voice_cuckoo(Chip *chip, float t)
{
    const bool first = t < 0.2f;
    const float local = first ? t : t - 0.2f;
    const float length = first ? 0.2f : 0.3f;
    const float note = sinf(TAU * (first ? 1318.5f : 987.8f) * t) * fade_in(local, 0.008f) * fade_out(local, length);
    return note * 0.8f + noise(chip, 0, 4000.0f) * 0.3f * expf(-t / 0.01f);
}
