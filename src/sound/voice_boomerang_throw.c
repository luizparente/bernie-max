/*
 * voice_boomerang_throw.[ch] - SOUND_BOOMERANG_THROW: a charge through the
 *   wind-up, a crack and whoosh at the snap, a bright ring.
 */
#include "sound/voice_boomerang_throw.h"

#include <math.h>

#include "sound/synth.h"

/*
 * The golden boomerang thrown, in time with Bernie's throw: it starts as he
 * coils. For 0.2 s a charge climbs, three sines a fifth and an octave apart
 * sliding up from 520 Hz to over 2 kHz with a growing shimmer, a swell of
 * airy noise and a low rumble tightening under it. At 0.2 s the arm snaps
 * through: a crack of noise, a thump, a whoosh (band-passed noise that starts
 * bright and sinks as it flies away) and a golden bell struck, partials a fifth
 * and an octave up, with a quick glassy glide on top. Then what is left is the
 * hum of it spinning away, chopping 7.5 times a second and fading.
 */
#define BOOMERANG_THROW_SNAP 0.20f

float voice_boomerang_throw(Chip *chip, float t)
{
    const float snap = BOOMERANG_THROW_SNAP;
    float out = 0.0f;

    if (t < snap) {
        const float c = t / snap;                       /* 0 -> 1 through the charge */
        const float glide = 520.0f * powf(2.0f, 2.1f * c * c);
        const float vib = 1.0f + 0.012f * sinf(TAU * 22.0f * t) * c;
        const float level = c * c * (0.35f + 0.65f * c);
        out += level * (sinf(TAU * glide * vib * t) +
                        0.6f * sinf(TAU * glide * 1.5f * t) +
                        0.35f * sinf(TAU * glide * 2.0f * vib * t));
        chip->smooth_slow += 0.05f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) -
                                      chip->smooth_slow);
        out += 0.9f * c * c * (noise(chip, 1, 9000.0f) - 3.0f * chip->smooth_slow) * 0.35f;
        out += 0.5f * c * sinf(TAU * (70.0f + 90.0f * c) * t);
    } else {
        const float s = t - snap;
        const float crack = noise(chip, 0, 14000.0f) * expf(-s / 0.012f);
        const float thump = sinf(TAU * (48.0f + 80.0f * expf(-30.0f * s)) * s) *
                            expf(-s / 0.09f);

        /* The whoosh: a bright rush that darkens and thins as it goes. */
        const float open = 0.08f + 0.55f * expf(-s / 0.16f);
        chip->smooth += open * (noise(chip, 1, (float)SYNTH_RATE / 2.0f) - chip->smooth);
        chip->smooth_slow += 0.04f * (chip->smooth - chip->smooth_slow);
        const float whoosh = (chip->smooth - chip->smooth_slow) * 4.5f *
                             fade_in(s, 0.006f) * expf(-s / 0.22f);

        /* The golden bell: struck, inharmonic, long. */
        static const float k_partial[4] = { 1568.0f, 2349.0f, 3136.0f, 4328.0f };
        static const float k_level[4] = { 1.0f, 0.55f, 0.4f, 0.22f };
        static const float k_ring[4] = { 0.42f, 0.3f, 0.22f, 0.14f };
        float bell = 0.0f;
        for (int k = 0; k < 4; k++) {
            bell += k_level[k] * sinf(TAU * k_partial[k] * s) *
                    fade_in(s, 0.0015f) * expf(-s / k_ring[k]);
        }
        const float glide = sinf(TAU * (2200.0f * s + 2600.0f / 30.0f *
                                        (1.0f - expf(-30.0f * s)))) *
                            expf(-s / 0.05f);

        /* The spin it leaves behind: a hum chopped 7.5 times a second. */
        const float chop = 0.5f + 0.5f * cosf(TAU * 7.5f * s);
        const float hum = (sinf(TAU * 330.0f * s) + 0.4f * sinf(TAU * 661.0f * s)) *
                          chop * fade_in(s, 0.05f) * expf(-s / 0.3f);

        out += 0.9f * crack + 1.0f * thump + whoosh + 0.42f * bell +
               0.3f * glide + 0.35f * hum;
    }
    return out;
}
