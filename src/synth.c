#include "synth.h"

#include <math.h>
#include <string.h>
#include <stdlib.h>

#include "mathutil.h"
#include "rng.h"

#define TAU 6.28318530717958647692f

/* Samples at the start and end of a sound that are faded in and out, so it
 * never pops: far too short to soften an attack the ear can notice. */
#define HEAD_FADE_SAMPLES 24
#define TAIL_FADE_SAMPLES 96

/* Pitch slides move in steps this many times a second, as on a game console. */
#define PITCH_STEPS_PER_SECOND 120.0f

enum {
    OSCILLATORS = 3,
    NOISE_CHANNELS = 2
};

/* Everything a voice needs to remember from one sample to the next. */
typedef struct Chip {
    Rng rng;
    float phase[OSCILLATORS];       /* in cycles, 0 .. 1 */
    float held[NOISE_CHANNELS];     /* the noise level being held */
    float clock[NOISE_CHANNELS];    /* cycles since it was last redrawn */
    float smooth;                   /* low-passed noise, for the growl */
    float smooth_slow;              /* ...and a slower one, for the whoosh */
} Chip;

typedef float (*VoiceFn)(Chip *chip, float t);

typedef struct SoundSpec {
    float seconds;
    float peak;         /* loudest sample after levelling, 0 .. 1 */
    uint32_t seed;      /* for its noise */
    VoiceFn voice;
    bool loops;         /* made to repeat: see synth_is_loop */
} SoundSpec;

/* ---- Building blocks ------------------------------------------------------- */

/* The time `t` snapped to the pitch step it falls in. */
static float stepped(float t)
{
    return floorf(t * PITCH_STEPS_PER_SECOND) / PITCH_STEPS_PER_SECOND;
}

/* Moves oscillator `osc` on by one sample at `freq` Hz; returns its phase. */
static float advance(Chip *chip, int osc, float freq)
{
    float phase = chip->phase[osc] + freq / (float)SYNTH_RATE;
    phase -= floorf(phase);
    chip->phase[osc] = phase;
    return phase;
}

static float pulse(Chip *chip, int osc, float freq, float duty)
{
    return advance(chip, osc, freq) < duty ? 1.0f : -1.0f;
}

static float saw(Chip *chip, int osc, float freq)
{
    return 2.0f * advance(chip, osc, freq) - 1.0f;
}

static float sine(Chip *chip, int osc, float freq)
{
    return sinf(TAU * advance(chip, osc, freq));
}

/* A pulse wave of a steady pitch, `t` seconds in: needs no remembered phase. */
static float pulse_at(float freq, float t, float duty)
{
    const float cycles = freq * t;
    return cycles - floorf(cycles) < duty ? 1.0f : -1.0f;
}

/* White noise, redrawn `rate` times a second (lower is a duller rumble). */
static float noise(Chip *chip, int channel, float rate)
{
    chip->clock[channel] += rate / (float)SYNTH_RATE;
    if (chip->clock[channel] >= 1.0f) {
        chip->clock[channel] -= floorf(chip->clock[channel]);
        chip->held[channel] = rng_float(&chip->rng, -1.0f, 1.0f);
    }
    return chip->held[channel];
}

/* 1 at the start, 0 once `length` seconds have passed. */
static float fade_out(float t, float length)
{
    return maxf(1.0f - t / length, 0.0f);
}

/* Climbs to 1 over the first `length` seconds. */
static float fade_in(float t, float length)
{
    return minf(t / length, 1.0f);
}

/* ---- The effects ----------------------------------------------------------- */

/*
 * Jump: one pulse wave sliding up a little over an octave and a half in steps,
 * with a fatter one an octave under it, then holding and dying away.
 */
static float voice_jump(Chip *chip, float t)
{
    const float rise = minf(stepped(t) / 0.17f, 1.0f);
    const float freq = 300.0f * powf(2.0f, 1.7f * rise);
    const float lead = pulse(chip, 0, freq, 0.5f);
    const float under = pulse(chip, 1, freq * 0.5f, 0.25f);
    const float level = fade_in(t, 0.002f) *
                        (t < 0.09f ? 1.0f : fade_out(t - 0.09f, 0.19f));
    return (lead + 0.45f * under) * level;
}

/*
 * Punch: a crack of noise that dulls quickly, a blip dropping from a squeak to
 * a low note, and a thump of low sine for the weight behind the fist.
 */
static float voice_punch(Chip *chip, float t)
{
    const float crack = noise(chip, 0, 12000.0f - 9000.0f * minf(t / 0.06f, 1.0f)) *
                        expf(-t / 0.022f);
    const float blip = pulse(chip, 0, 160.0f + 900.0f * expf(-22.0f * stepped(t)),
                             0.5f) * fade_out(t, 0.13f);
    const float thump = sine(chip, 1, 55.0f + 70.0f * expf(-35.0f * t)) *
                        expf(-t / 0.06f);
    return 0.8f * crack + 0.5f * blip + 0.9f * thump;
}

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

    for (int k = 2; k >= 0; k--) {
        if (t >= starts[k]) {
            const float local = t - starts[k];
            return local < length
                       ? 0.5f * pulse_at(freqs[k], local, 0.125f) *
                             fade_out(local, length)
                       : 0.0f;
        }
    }
    return 0.0f;
}

static float bell(float t)
{
    static const float roots[2] = { 233.08f, 325.0f };   /* A#3, and a flat E4 above it */
    static const float ratios[4] = { 1.0f, 2.76f, 5.40f, 8.93f };
    static const float levels[4] = { 1.0f, 0.6f, 0.35f, 0.2f };

    if (t < 0.0f) {
        return 0.0f;
    }
    float sum = 0.0f;
    for (int r = 0; r < 2; r++) {
        for (int p = 0; p < 4; p++) {
            const float ring = 0.55f / (1.0f + 0.4f * (float)p);
            sum += levels[p] * sinf(TAU * roots[r] * ratios[p] * t) *
                   expf(-t / ring);
        }
    }
    return 0.28f * fade_in(t, 0.002f) * sum;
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

static float voice_snowman_awake(Chip *chip, float t)
{
    return zaps(t) + bell(t - 0.15f) + growl(chip, t - 0.18f);
}

/*
 * Present break: the wrapping crunches (noise, gated into crackles), a round
 * pop under it, and a sparkling run of five rising notes as the gift spills.
 */
static float voice_present_break(Chip *chip, float t)
{
    static const float notes[5] = { 1046.5f, 1318.5f, 1568.0f, 2093.0f, 2637.0f };

    const float gate = noise(chip, 1, 700.0f) > 0.0f ? 1.0f : 0.3f;
    const float crunch = noise(chip, 0, 9000.0f) * gate * expf(-t / 0.035f);
    const float pop = sine(chip, 0, 220.0f + 380.0f * expf(-50.0f * t)) *
                      expf(-t / 0.04f);

    float sparkle = 0.0f;
    for (int k = 0; k < 5; k++) {
        const float local = t - 0.045f - 0.05f * (float)k;
        if (local >= 0.0f) {
            sparkle += (0.3f * pulse_at(notes[k], local, 0.25f) +
                        0.15f * sinf(TAU * 2.0f * notes[k] * local)) *
                       fade_in(local, 0.002f) * expf(-local / 0.09f);
        }
    }
    return 0.7f * crunch + 0.8f * pop + sparkle;
}

/*
 * Candy cane break: a dry snap with a quick falling crack, then eight glassy
 * tinkles spilling one after another, each a sine with an inharmonic overtone.
 */
static float voice_cane_break(Chip *chip, float t)
{
    static const float freqs[8] = { 2349.0f, 3136.0f, 2794.0f, 3951.0f,
                                    3520.0f, 4699.0f, 3322.0f, 5274.0f };
    static const float starts[8] = { 0.012f, 0.038f, 0.070f, 0.105f,
                                     0.150f, 0.200f, 0.260f, 0.330f };
    static const float levels[8] = { 0.9f, 0.8f, 0.7f, 0.65f,
                                     0.55f, 0.45f, 0.35f, 0.28f };

    const float click = noise(chip, 1, 16000.0f) * expf(-t / 0.008f);
    const float crack = sinf(TAU * (900.0f * t + 2600.0f / 80.0f *
                                    (1.0f - expf(-80.0f * t)))) *
                        expf(-t / 0.012f);

    float tinkles = 0.0f;
    for (int k = 0; k < 8; k++) {
        const float local = t - starts[k];
        if (local >= 0.0f) {
            const float ring = 0.07f + 0.005f * (float)k;
            tinkles += levels[k] *
                       (sinf(TAU * freqs[k] * local) +
                        0.4f * sinf(TAU * 2.76f * freqs[k] * local)) *
                       fade_in(local, 0.001f) * expf(-local / ring);
        }
    }
    return 0.9f * click + 0.5f * crack + 0.5f * tinkles;
}

/*
 * Pick up: the "item get" of an 80's game. Three notes climbing a major chord,
 * two quick and the last held with a slight shake, in a hollow square wave
 * with a triangle-ish octave over the top for sparkle.
 */
static float voice_pickup(Chip *chip, float t)
{
    static const float freqs[3] = { 784.0f, 1046.5f, 1318.5f };    /* G5 C6 E6 */
    static const float starts[3] = { 0.0f, 0.06f, 0.12f };
    static const float rings[3] = { 0.05f, 0.05f, 0.11f };

    (void)chip;
    float sum = 0.0f;
    for (int k = 0; k < 3; k++) {
        const float local = t - starts[k];
        if (local < 0.0f) {
            continue;
        }
        const float shake = k == 2 ? 1.0f + 0.006f * sinf(TAU * 9.0f * local) : 1.0f;
        const float freq = freqs[k] * shake;
        sum += (0.6f * pulse_at(freq, local, 0.5f) +
                0.25f * sinf(TAU * 2.0f * freq * local)) *
               fade_in(local, 0.002f) * expf(-local / rings[k]);
    }
    return sum;
}

/*
 * Hurt: an ugly crunch of noise and a low thud at the moment of impact, then a
 * narrow pulse wave sagging from a yelp down to a groan while it wobbles, like
 * a cartoon "ow" that runs out of air.
 */
static float voice_hurt(Chip *chip, float t)
{
    const float crunch = noise(chip, 0, 6000.0f) * expf(-t / 0.045f);
    const float thud = sine(chip, 1, 50.0f + 90.0f * expf(-30.0f * t)) *
                       expf(-t / 0.07f);
    const float sag = 1.0f - expf(-4.5f * t);                 /* 0 -> ~1 */
    const float wobble = 1.0f + 0.05f * sinf(TAU * 16.0f * t) * sag;
    const float freq = (880.0f - 650.0f * sag) * wobble;
    const float yelp = pulse(chip, 2, freq, 0.25f) *
                       fade_in(t, 0.004f) * fade_out(t, 0.38f);
    return 0.6f * crunch + 0.9f * thud + 0.55f * yelp;
}

/*
 * Cane throw: air rushing past a spinning stick. Band-passed noise (the gap
 * between a fast and a slow low-pass) swells and fades under a sine envelope,
 * a thin whistle rises and falls past you like a Doppler pass, shaken by the
 * cane's spin, and a tiny candy "tick" marks the moment it leaves the hand.
 */
static float voice_cane_throw(Chip *chip, float t)
{
    const float length = 0.30f;
    const float pass = maxf(sinf(3.14159265f * minf(t / length, 1.0f)), 0.0f);
    const float swell = powf(pass, 1.5f);
    const float raw = noise(chip, 0, (float)SYNTH_RATE / 2.0f);
    chip->smooth += (0.34f - 0.22f * swell) * (raw - chip->smooth);
    chip->smooth_slow += 0.04f * (raw - chip->smooth_slow);
    const float air = (chip->smooth - chip->smooth_slow) * swell;

    const float whistle = sine(chip, 1, 700.0f + 800.0f * pass) *
                          (0.55f + 0.45f * sinf(TAU * 26.0f * t)) * swell;
    const float tick = sinf(TAU * 3136.0f * t) * expf(-t / 0.012f);
    return 2.2f * air + 0.28f * whistle + 0.3f * tick;
}

/*
 * A raspy squawk: two clipped sawtooth voices a fifth apart, bending up by
 * `rise` and sagging back, shaken by a fast vibrato. `st` is seconds since it
 * began (nothing before it); `pitch` is its base frequency in Hz.
 */
static float squawk(Chip *chip, float st, float pitch, float rise, float length)
{
    if (st <= 0.0f) {
        return 0.0f;
    }
    const float bend = 1.0f + rise * minf(st / 0.05f, 1.0f) -
                       0.7f * rise * minf(maxf(st - 0.05f, 0.0f) / 0.15f, 1.0f);
    const float freq = pitch * bend * (1.0f + 0.04f * sinf(TAU * 32.0f * st));
    const float rasp = 0.6f * saw(chip, 1, freq) + 0.4f * saw(chip, 2, freq * 1.5f);
    return tanhf(2.5f * rasp) * fade_in(st, 0.004f) * fade_out(st, length);
}

/*
 * Enemy hit (the first blow: it tumbles but comes back): a hollow "bonk" with
 * a click on top and a short, indignant squawk, the penguin's "wak!".
 */
static float voice_enemy_hit(Chip *chip, float t)
{
    const float click = noise(chip, 0, 16000.0f) * expf(-t / 0.006f);
    const float bonk = sine(chip, 0, 110.0f + 170.0f * expf(-45.0f * t)) *
                       expf(-t / 0.06f);
    return 0.7f * click + 1.0f * bonk + 0.45f * squawk(chip, t - 0.03f, 430.0f, 0.5f, 0.2f);
}

/*
 * Enemy banished (the finishing blow: it is sent off the screen for good): a
 * heavier whack, a higher, longer squawk, a whistle that sails off and
 * fades, and a little star-twinkle at the end, "blasting off again".
 */
static float voice_enemy_banish(Chip *chip, float t)
{
    static const float twinkle[3] = { 3136.0f, 3951.0f, 4699.0f };

    const float click = noise(chip, 0, 14000.0f) * expf(-t / 0.01f);
    const float whack = sine(chip, 0, 70.0f + 200.0f * expf(-40.0f * t)) *
                        expf(-t / 0.09f);
    const float yell = squawk(chip, t - 0.03f, 560.0f, 0.8f, 0.3f);

    const float wt = t - 0.1f;
    const float whistle = wt > 0.0f
        ? sinf(TAU * (450.0f * wt + 300.0f * (1.0f - expf(-4.0f * wt)))) *
              fade_in(wt, 0.01f) * fade_out(wt, 0.6f)
        : 0.0f;

    float stars = 0.0f;
    for (int k = 0; k < 3; k++) {
        const float local = t - 0.55f - 0.07f * (float)k;
        if (local >= 0.0f) {
            stars += sinf(TAU * twinkle[k] * local) * fade_in(local, 0.002f) *
                     expf(-local / 0.08f);
        }
    }
    return 0.8f * click + 1.1f * whack + 0.5f * yell + 0.3f * whistle + 0.25f * stars;
}

/*
 * Snow scoop: a hand dragged through snow, kept mild. Band-passed noise (a fast
 * low-pass minus a slow one) swells and fades over about a fifth of a second,
 * chopped into grains by a slow noise so it crunches and scrapes rather than
 * hisses.
 */
static float voice_snow_scoop(Chip *chip, float t)
{
    const float length = 0.22f;
    const float raw = noise(chip, 0, (float)SYNTH_RATE / 2.0f);
    chip->smooth += 0.2f * (raw - chip->smooth);
    chip->smooth_slow += 0.05f * (raw - chip->smooth_slow);
    const float grain = 0.45f + 0.55f * fabsf(noise(chip, 1, 70.0f));
    const float swell = powf(maxf(sinf(3.14159265f * minf(t / length, 1.0f)), 0.0f), 0.8f);
    return 2.0f * (chip->smooth - chip->smooth_slow) * grain * swell;
}

/*
 * Snowball throw, for Bernie and the snowmen alike: a classic arcade shot. A
 * pulse wave zips up and drops away in steps while its width sweeps from thin
 * and nasal to square, and a quieter copy trails it a moment later, like the
 * echo of a coin-op cabinet.
 */
static float shot_freq(float t)
{
    const float s = stepped(t);
    if (s < 0.04f) {
        return 600.0f * powf(2.5f, s / 0.04f);                      /* 600 -> 1500 */
    }
    return 1500.0f * powf(0.3f, minf((s - 0.04f) / 0.12f, 1.0f));   /* 1500 -> 450 */
}

static float shot_voice(Chip *chip, int osc, float t)
{
    const float duty = 0.125f + 0.375f * minf(t / 0.16f, 1.0f);
    return pulse(chip, osc, shot_freq(t), duty) * fade_in(t, 0.002f);
}

static float voice_snowball_throw(Chip *chip, float t)
{
    const float echo_t = t - 0.05f;
    const float main = shot_voice(chip, 0, t) * fade_out(t, 0.17f);
    const float echo = echo_t > 0.0f
        ? 0.35f * shot_voice(chip, 1, echo_t) * fade_out(echo_t, 0.17f)
        : 0.0f;
    return main + echo;
}

/*
 * Snowball impact, kept mild: a soft, dull puff of low-passed noise, a small
 * low thump under it, and a few fine flakes of noise, over in about a tenth of
 * a second.
 */
static float voice_snowball_hit(Chip *chip, float t)
{
    chip->smooth += 0.18f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float puff = chip->smooth * fade_in(t, 0.004f) * expf(-t / 0.04f);
    const float thump = sine(chip, 1, 70.0f + 60.0f * expf(-40.0f * t)) *
                        expf(-t / 0.05f);
    const float flakes = noise(chip, 1, 5000.0f) * expf(-t / 0.02f);
    return 2.4f * puff + 0.7f * thump + 0.12f * flakes;
}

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

static float voice_boomerang_throw(Chip *chip, float t)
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

/*
 * The boomerang landing in his hand: a leathery slap (a burst of noise through
 * a low band and a dull thump), then a quick bright two-note chime, a fifth
 * apart, each with the bell's inharmonic overtone, and a tiny high glitter.
 */
static float voice_boomerang_catch(Chip *chip, float t)
{
    chip->smooth += 0.3f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    const float slap = chip->smooth * 2.2f * fade_in(t, 0.0008f) * expf(-t / 0.018f);
    const float thump = sinf(TAU * (60.0f + 110.0f * expf(-45.0f * t)) * t) *
                        expf(-t / 0.05f);

    static const float k_freq[2] = { 1568.0f, 2349.0f };    /* G6, D7 */
    static const float k_start[2] = { 0.030f, 0.085f };
    float chime = 0.0f;
    for (int k = 0; k < 2; k++) {
        const float local = t - k_start[k];
        if (local >= 0.0f) {
            chime += (sinf(TAU * k_freq[k] * local) +
                      0.4f * sinf(TAU * 2.76f * k_freq[k] * local)) *
                     fade_in(local, 0.001f) * expf(-local / 0.12f);
        }
    }
    const float local = t - 0.11f;
    const float glitter = local >= 0.0f
        ? sinf(TAU * 4698.0f * local) * expf(-local / 0.045f) : 0.0f;
    return 0.9f * slap + 0.8f * thump + 0.55f * chime + 0.2f * glitter;
}

/*
 * The boomerang in the air, a loop 0.8 s long: its spin, two blades going by
 * 7.5 times a second. A hum of three frequencies (multiples of 1.25 Hz, so each
 * makes a whole number of cycles in the loop) swells with every pass, a rush of
 * band-passed air with it, and a thin gold shimmer rings on top.
 */
static float voice_boomerang_whirr(Chip *chip, float t)
{
    const float pass = 0.5f + 0.5f * cosf(TAU * 7.5f * t);   /* 1 at each blade going by */
    const float swell = 0.25f + 0.75f * pass * pass;

    const float hum = sinf(TAU * 330.0f * t) + 0.5f * sinf(TAU * 495.0f * t + 0.6f) +
                      0.3f * sinf(TAU * 661.25f * t + 1.3f);
    chip->smooth += 0.16f * (noise(chip, 0, (float)SYNTH_RATE / 2.0f) - chip->smooth);
    chip->smooth_slow += 0.02f * (chip->smooth - chip->smooth_slow);
    const float air = (chip->smooth - chip->smooth_slow) * 5.0f;
    const float shimmer = sinf(TAU * 1761.25f * t) * (0.6f + 0.4f * sinf(TAU * 3.75f * t)) +
                          0.5f * sinf(TAU * 2642.5f * t + 0.8f);
    return swell * (0.55f * hum + air) + 0.07f * shimmer * (0.4f + 0.6f * pass);
}

/*
 * Countdown: a short clean arcade "bleep": a square wave at C6 with a quiet
 * square an octave below for body, a hard attack, held a moment and cut off
 * quickly, so that five in a row stay distinct.
 */
static float voice_countdown(Chip *chip, float t)
{
    (void)chip;
    const float hold = 0.07f;
    const float gate = t < hold ? 1.0f : fade_out(t - hold, 0.05f);
    const float tone = 0.7f * pulse_at(1046.5f, t, 0.5f) +
                       0.3f * pulse_at(523.25f, t, 0.5f);
    return tone * fade_in(t, 0.002f) * gate;
}

/*
 * Coin: the "bling" of a ring in Sonic the Hedgehog: a bright note, then a
 * fifth higher that rings on. Each note is a pure tone with a little edge to
 * it (a thin pulse and the octave), and the long one has a detuned twin that
 * beats against it, a shimmer, and a tinkle two octaves up that dies fast.
 */
static float voice_coin(Chip *chip, float t)
{
    (void)chip;
    const float duration = 0.42f;
    const float f1 = 1568.0f;                       /* G6 */
    const float f2 = 2349.3f;                       /* D7 */
    const float change = 0.058f;
    float sum;

    if (t < change) {
        sum = (0.55f * sinf(TAU * f1 * t) + 0.22f * sinf(TAU * 2.0f * f1 * t) +
               0.14f * pulse_at(f1, t, 0.25f)) *
              fade_in(t, 0.002f) * expf(-t / 0.09f);
    } else {
        const float local = t - change;
        const float body = 0.55f * sinf(TAU * f2 * local) +
                           0.30f * sinf(TAU * f2 * 1.006f * local) +
                           0.16f * pulse_at(f2, local, 0.25f);
        const float tinkle = 0.22f * sinf(TAU * 4.0f * f2 * local) * expf(-local / 0.04f);
        sum = (body * expf(-local / 0.13f) + tinkle) * fade_in(local, 0.002f);
    }
    /* A short tail so it ends on silence. */
    return sum * minf((duration - t) / 0.06f, 1.0f);
}

/* ---- Rendering ------------------------------------------------------------- */

/* Indexed by SoundId. */
static const SoundSpec specs[SOUND_COUNT] = {
    [SOUND_JUMP]          = { 0.28f, 0.50f, 11u, voice_jump },
    [SOUND_PUNCH]         = { 0.17f, 0.80f, 12u, voice_punch },
    [SOUND_SNOWMAN_AWAKE] = { 1.15f, 0.85f, 13u, voice_snowman_awake },
    [SOUND_PRESENT_BREAK] = { 0.50f, 0.65f, 14u, voice_present_break },
    [SOUND_CANE_BREAK]    = { 0.70f, 0.60f, 15u, voice_cane_break },
    [SOUND_PICKUP]        = { 0.34f, 0.55f, 16u, voice_pickup },
    [SOUND_HURT]          = { 0.42f, 0.80f, 17u, voice_hurt },
    [SOUND_CANE_THROW]    = { 0.32f, 0.60f, 18u, voice_cane_throw },
    [SOUND_ENEMY_HIT]     = { 0.32f, 0.75f, 19u, voice_enemy_hit },
    [SOUND_ENEMY_BANISH]  = { 0.95f, 0.80f, 20u, voice_enemy_banish },
    [SOUND_SNOW_SCOOP]    = { 0.22f, 0.35f, 21u, voice_snow_scoop },
    [SOUND_SNOWBALL_THROW] = { 0.24f, 0.45f, 22u, voice_snowball_throw },
    [SOUND_SNOWBALL_HIT]  = { 0.14f, 0.38f, 23u, voice_snowball_hit },
    [SOUND_BOOMERANG_THROW] = { 0.95f, 0.72f, 24u, voice_boomerang_throw, false },
    [SOUND_BOOMERANG_CATCH] = { 0.34f, 0.62f, 25u, voice_boomerang_catch, false },
    [SOUND_BOOMERANG_WHIRR] = { 0.80f, 0.50f, 26u, voice_boomerang_whirr, true },
    [SOUND_COUNTDOWN]     = { 0.13f, 0.40f, 27u, voice_countdown, false },
    [SOUND_COIN]          = { 0.42f, 0.52f, 28u, voice_coin, false }
};

static bool known(SoundId id)
{
    return (int)id >= 0 && (int)id < SOUND_COUNT;
}

float synth_duration(SoundId id)
{
    return known(id) ? specs[id].seconds : 0.0f;
}

bool synth_is_loop(SoundId id)
{
    return known(id) && specs[id].loops;
}

bool synth_render(SoundId id, Sample *out)
{
    out->data = NULL;
    out->length = 0;
    if (!known(id)) {
        return false;
    }

    const SoundSpec *spec = &specs[id];
    const int length = (int)(spec->seconds * (float)SYNTH_RATE);
    float *wave = calloc((size_t)length, sizeof *wave);
    int16_t *data = malloc((size_t)length * sizeof *data);
    if (wave == NULL || data == NULL) {
        free(wave);
        free(data);
        return false;
    }

    Chip chip = { .rng = { 0 } };
    rng_seed(&chip.rng, spec->seed);
    float loudest = 0.0f;
    /* A loop is run round twice, the first time only to settle the filters. */
    const int passes = spec->loops ? 2 : 1;
    for (int pass = 0; pass < passes; pass++) {
        loudest = 0.0f;
        if (pass > 0) {
            /* Same noise again, so the second round is the first one settled. */
            rng_seed(&chip.rng, spec->seed);
            memset(chip.held, 0, sizeof chip.held);
            memset(chip.clock, 0, sizeof chip.clock);
        }
        for (int i = 0; i < length; i++) {
            const int from_end = length - 1 - i;
            const float head = spec->loops ? 1.0f
                : minf((float)i / (float)HEAD_FADE_SAMPLES, 1.0f);
            const float tail = spec->loops ? 1.0f
                : minf((float)from_end / (float)TAIL_FADE_SAMPLES, 1.0f);
            wave[i] = spec->voice(&chip, (float)i / (float)SYNTH_RATE) * head * tail;
            loudest = maxf(loudest, fabsf(wave[i]));
        }
    }

    /* Level it to the sound's own peak, so none is louder than it should be. */
    const float gain = loudest > 0.0f ? spec->peak / loudest : 0.0f;
    for (int i = 0; i < length; i++) {
        data[i] = (int16_t)lrintf(wave[i] * gain * 32767.0f);
    }
    free(wave);

    out->data = data;
    out->length = length;
    return true;
}

void sample_free(Sample *sample)
{
    free(sample->data);
    sample->data = NULL;
    sample->length = 0;
}
