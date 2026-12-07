/*
 * voice_snowman_awake.[ch] - SOUND_SNOWMAN_AWAKE: eyes zap on, a cracked bell
 *   tolls, an evil growl.
 */
#include "sound/voice_snowman_awake.h"

#include <math.h>

#include "sound/synth.h"
#include "sound/voice_bell.h"

/*
 * Snowman awake, in three parts: its eyes zap on (three bright, short buzzes),
 * a cracked bell tolls (two rings a tritone apart, the upper one flat so they
 * beat, each with the clanging overtones of a real bell), and under it an evil
 * growl: two sawtooth voices a tritone apart, gargled by a fast tremolo, mixed
 * with rumbling noise and driven into soft clipping.
 */
static float zaps(float t)
{
    static const float starts[3] = { 0.0f, 0.055f, 0.11f };
    static const float freqs[3] = { 2300.0f, 1500.0f, 3100.0f };
    const float length = 0.04f;

    int k = 2;                                      /* the latest blip that has begun by `t` */
    while (k > 0 && t < starts[k]) {
        k--;
    }
    const float local = t - starts[k];
    return local >= 0.0f && local < length
               ? 0.5f * pulse_at(freqs[k], local, 0.125f) * fade_out(local, length)
               : 0.0f;
}

static float growl(Chip *chip, float t)
{
    if (t < 0.0f) {
        return 0.0f;
    }
    const float vibrato = 1.0f + 0.04f * sinf(TAU * 7.0f * t);
    const float freq = (45.0f + 75.0f * expf(-0.8f * t)) * vibrato;
    const float low = saw(chip, 0, freq);
    const float tritone = saw(chip, 1, freq * 1.4142f);
    chip->smooth += 0.15f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float gargle = 0.55f + 0.45f * sinf(TAU * (22.0f + 10.0f * t) * t);
    const float raw = (0.7f * low + 0.4f * tritone + 0.5f * chip->smooth) * gargle;
    return 0.9f * tanhf(2.2f * raw) * fade_in(t, 0.03f) * expf(-t / 0.55f);
}

float voice_snowman_awake(Chip *chip, float t)
{
    return zaps(t) + bell(t - 0.15f) + growl(chip, t - 0.18f);
}
