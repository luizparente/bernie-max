#include "sound/music.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"
#include "core/mathutil.h"
#include "core/rng.h"

enum {
    LOOP = MUSIC_FRAMES,
    BEAT = MUSIC_SAMPLES_PER_BEAT,
    BAR = MUSIC_SAMPLES_PER_BEAT * MUSIC_BEATS_PER_BAR,
    BARS = MUSIC_BARS
};

#define RATE ((float)MUSIC_RATE)

/* ============================================================================
 * Mixing levels. Everything is relative; the master stage levels the result.
 * ========================================================================== */

#define GAIN_PAD        0.088f
#define GAIN_BASS       0.72f
#define GAIN_ARP        0.46f
#define GAIN_MELODY     0.78f
#define GAIN_LEAD       0.20f
#define GAIN_CHOIR      0.42f
#define GAIN_CELLO      0.19f
#define GAIN_DRUM       0.62f
#define GAIN_SHAKER     0.55f
#define GAIN_SLEIGH     0.28f
#define GAIN_SPARKLE    0.34f
#define GAIN_GLISS      0.38f
#define GAIN_WIND       1.60f

#define REVERB_WET      0.95f   /* the reverb's return against the dry mix */
#define TARGET_RMS      0.105f  /* the master's loudness before the limiter */

/* ============================================================================
 * The mix bus: left, right, and a mono send that feeds the reverb. Positions
 * are circular: whatever runs past the end of the loop lands at its start.
 * ========================================================================== */

/* ============================================================================
 * Tones: short sounds rendered once per pitch and placed many times.
 * ========================================================================== */

typedef struct Library {
    Tone celesta[128];      /* struck steel bars, bright */
    Tone soft[128];         /* the same struck gently: duller */
    Tone glass[128];        /* tiny glass bells for the stars */
    Tone bass[128];
    Tone drum;
    Tone shaker[3];
    Tone sleigh;
    bool failed;            /* some allocation failed */
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->celesta[i].data);
        free(lib->soft[i].data);
        free(lib->glass[i].data);
        free(lib->bass[i].data);
    }
    free(lib->drum.data);
    for (int i = 0; i < 3; i++) {
        free(lib->shaker[i].data);
    }
    free(lib->sleigh.data);
}

static bool tone_alloc(Library *lib, Tone *tone, int length)
{
    if (!kit_tone_alloc(tone, length)) {
        lib->failed = true;
        return false;
    }
    return true;
}

/* A struck tone built from partials (the kit's), noting a failed allocation in the library. */
static void additive_tone(Library *lib, Tone *tone, float freq, float seconds,
                          int count, const float *ratio, const float *level,
                          const float *decay, float tau)
{
    if (!kit_additive_tone(tone, freq, seconds, count, ratio, level, decay, tau)) {
        lib->failed = true;
    }
}

static void add_click(Tone *tone, float level, float seconds, uint32_t seed)
{
    kit_add_click(tone, level, seconds, seed);
}

static int clamp_midi(int midi)
{
    return midi < 0 ? 0 : (midi > 127 ? 127 : midi);
}

/*
 * The celesta: steel bars struck with a mallet. A strong fundamental, bright
 * upper partials that die sooner (one slightly inharmonic for the metal), and
 * higher bars ring shorter. `soft` is the same bar struck gently: duller.
 */
static const Tone *celesta(Library *lib, int midi, bool soft)
{
    midi = clamp_midi(midi);
    Tone *tone = soft ? &lib->soft[midi] : &lib->celesta[midi];
    if (tone->data == NULL) {
        static const float ratio[4] = { 1.0f, 2.0f, 4.0f, 5.4f };
        static const float decay[4] = { 1.0f, 0.55f, 0.32f, 0.18f };
        const float upper = soft ? 0.40f : 1.0f;
        const float level[4] = { 1.0f, 0.42f * upper, 0.26f * upper, 0.12f * upper };
        const float freq = dsp_midi_hz((float)midi);
        const float tau = clampf(0.62f * powf(440.0f / freq, 0.28f), 0.22f, 1.0f);
        additive_tone(lib, tone, freq, 2.4f, 4, ratio, level, decay, tau);
        if (!soft && tone->data != NULL) {
            add_click(tone, 0.10f, 0.003f, 0xCE1E57Au + (uint32_t)midi);
        }
    }
    return tone;
}

/* A small glass bell, for the falling stars: pure, with a shimmering overtone. */
static const Tone *glass(Library *lib, int midi)
{
    midi = clamp_midi(midi);
    Tone *tone = &lib->glass[midi];
    if (tone->data == NULL) {
        static const float ratio[3] = { 1.0f, 2.76f, 5.4f };
        static const float level[3] = { 1.0f, 0.35f, 0.12f };
        static const float decay[3] = { 1.0f, 0.4f, 0.2f };
        const float freq = dsp_midi_hz((float)midi);
        const float tau = clampf(0.85f * powf(1000.0f / freq, 0.2f), 0.4f, 1.1f);
        additive_tone(lib, tone, freq, 2.0f, 3, ratio, level, decay, tau);
    }
    return tone;
}

/* A round, plucked bass: a sine with a little second and third. */
static const Tone *bass(Library *lib, int midi)
{
    midi = clamp_midi(midi);
    Tone *tone = &lib->bass[midi];
    if (tone->data == NULL) {
        static const float ratio[3] = { 1.0f, 2.0f, 3.0f };
        static const float level[3] = { 1.0f, 0.28f, 0.08f };
        static const float decay[3] = { 1.0f, 0.6f, 0.4f };
        additive_tone(lib, tone, dsp_midi_hz((float)midi), 3.2f, 3, ratio, level,
                      decay, 1.1f);
        /* A softer start than the bells: the pluck of a thumb, not a mallet. */
        const int attack = (int)(0.012f * RATE);
        for (int i = 0; i < attack && i < tone->length; i++) {
            tone->data[i] *= dsp_smooth((float)i / (float)attack);
        }
    }
    return tone;
}

/* A soft kettle drum: a sine that sinks a fourth over a thud of low noise. */
static const Tone *drum(Library *lib)
{
    Tone *tone = &lib->drum;
    if (tone->data == NULL && tone_alloc(lib, tone, (int)(1.8f * RATE))) {
        Rng rng;
        rng_seed(&rng, 0xD2D2u);
        float phase = 0.0f;
        float lp = 0.0f;
        const float a = dsp_onepole_coeff(240.0f, RATE);
        for (int i = 0; i < tone->length; i++) {
            const float t = (float)i / RATE;
            phase += (82.0f * (1.0f + 0.33f * expf(-9.0f * t))) / RATE;
            phase -= floorf(phase);
            lp += a * (rng_float(&rng, -1.0f, 1.0f) - lp);
            tone->data[i] = (sinf(DSP_TAU * phase) * expf(-t / 0.45f) +
                             1.6f * lp * expf(-t / 0.03f)) *
                            dsp_smooth(t / 0.004f) *
                            dsp_smooth((float)(tone->length - i) / (0.3f * RATE));
        }
    }
    return tone;
}

/* A shaker: fine noise, high-passed, in a short puff. Three of them, so a run
 * of beats does not sound like one sample repeated. */
static const Tone *shaker(Library *lib, int variant)
{
    Tone *tone = &lib->shaker[variant % 3];
    if (tone->data == NULL && tone_alloc(lib, tone, (int)(0.16f * RATE))) {
        Rng rng;
        rng_seed(&rng, 0x5EA0u + (uint32_t)variant);
        float lp = 0.0f;
        const float a = dsp_onepole_coeff(4800.0f, RATE);
        for (int i = 0; i < tone->length; i++) {
            const float x = rng_float(&rng, -1.0f, 1.0f);
            lp += a * (x - lp);
            const float t = (float)i / RATE;
            tone->data[i] = (x - lp) * dsp_smooth(t / 0.003f) *
                            expf(-t / (0.026f + 0.004f * (float)(variant % 3))) *
                            dsp_smooth((float)(tone->length - i) / (0.05f * RATE));
        }
    }
    return tone;
}

/* Sleigh bells: a cluster of tiny metal partials that shimmer for a moment. */
static const Tone *sleigh(Library *lib)
{
    Tone *tone = &lib->sleigh;
    if (tone->data == NULL) {
        static const float freqs[5] = { 3320.0f, 4180.0f, 5050.0f, 5710.0f, 6890.0f };
        static const float level[5] = { 1.0f, 0.8f, 0.7f, 0.5f, 0.4f };
        static const float ratio[1] = { 1.0f };
        static const float one[1] = { 1.0f };
        if (!tone_alloc(lib, tone, (int)(1.2f * RATE))) {
            return tone;
        }
        for (int k = 0; k < 5; k++) {
            Tone part = { NULL, 0 };
            const float lv[1] = { level[k] };
            additive_tone(lib, &part, freqs[k], 1.2f, 1, ratio, lv, one,
                          0.20f + 0.03f * (float)k);
            if (part.data == NULL) {
                continue;
            }
            for (int i = 0; i < part.length; i++) {
                /* A tremolo at slightly different speeds makes them glitter. */
                const float t = (float)i / RATE;
                const float shimmer = 0.65f + 0.35f * sinf(DSP_TAU * (9.0f + 2.3f * (float)k) * t);
                tone->data[i] += part.data[i] * shimmer;
            }
            free(part.data);
        }
        for (int i = 0; i < tone->length; i++) {
            tone->data[i] *= 0.4f;
        }
    }
    return tone;
}

static void place(Mix *mix, long start, const Tone *tone, float gain, float pan,
                  float send)
{
    mix_place(mix, start, tone, gain, pan, send);
}

/* ============================================================================
 * Sustained voices, rendered straight into the mix.
 * ========================================================================== */

/* Half the time two chords overlap as one changes to the next, in samples. */
#define CROSSFADE_HALF ((int)(0.6f * RATE))

/* One string-pad note held for `bars` bars (the kit's pad, with the soundtrack's crossfade). */
static void pad_note(Mix *mix, long start, int midi, float gain, float bright,
                     float send, int bars)
{
    mix_pad_note(mix, start, midi, gain, bright, send, bars * BAR, CROSSFADE_HALF);
}

/*
 * One choir note ("oh"): a sawtooth with a shy vibrato that grows in, shaped by
 * three vocal formants, held for `bars` bars with the same crossfades as the pad.
 */
static void choir_note(Mix *mix, long start, int midi, float gain, float send,
                       int bars, float pan)
{
    const float freq = dsp_midi_hz((float)midi);
    const int span = bars * BAR;
    const int total = span + 2 * CROSSFADE_HALF;
    Biquad f1[2], f2[2], f3[2];
    for (int c = 0; c < 2; c++) {
        biquad_bandpass(&f1[c], 470.0f, 5.0f, RATE);
        biquad_bandpass(&f2[c], 900.0f, 7.0f, RATE);
        biquad_bandpass(&f3[c], 2600.0f, 10.0f, RATE);
    }
    float gl;
    float gr;
    dsp_pan(pan, &gl, &gr);
    float phase[2] = { 0.13f, 0.58f };
    float lfo = 0.0f;
    int at = mix_wrap(mix, start - CROSSFADE_HALF);

    for (int i = 0; i < total; i++) {
        const float t = (float)i / RATE;
        const float rise = dsp_smooth((float)i / (float)(2 * CROSSFADE_HALF));
        const float fall = i > span
            ? dsp_smooth(1.0f - (float)(i - span) / (float)(2 * CROSSFADE_HALF))
            : 1.0f;
        lfo += 5.2f / RATE;
        lfo -= floorf(lfo);
        const float vib = 1.0f + 0.006f * dsp_smooth(t / 1.2f) * sinf(DSP_TAU * lfo);
        float out[2];
        for (int c = 0; c < 2; c++) {
            const float x = dsp_saw(&phase[c], freq * vib * (c == 0 ? 0.9975f : 1.0025f), RATE);
            out[c] = 0.8f * biquad_run(&f1[c], x) + 0.6f * biquad_run(&f2[c], x) +
                     0.15f * biquad_run(&f3[c], x);
        }
        const float env = rise * fall * gain;
        mix_put(mix, at, out[0] * env * gl * 1.4f, out[1] * env * gr * 1.4f, send);
        at = mix_next(mix, at);
    }
}

/*
 * A bowed cello-like note: two sawtooths a hair apart, a low-pass that opens a
 * little as the bow bites, a vibrato that arrives after the note has spoken.
 */
static void cello_note(Mix *mix, long start, float beats, int midi, float gain,
                       float send)
{
    const float freq = dsp_midi_hz((float)midi);
    const int held = (int)(beats * (float)BEAT * 0.97f);
    const int release = (int)(0.35f * RATE);
    const int total = held + release;
    Biquad lp;
    biquad_lowpass(&lp, 1000.0f, 0.8f, RATE);
    float phase[2] = { 0.2f, 0.7f };
    float lfo = 0.0f;
    int at = mix_wrap(mix, start);

    for (int i = 0; i < total; i++) {
        const float t = (float)i / RATE;
        const float attack = dsp_smooth(t / 0.12f);
        const float tail = i > held ? dsp_smooth(1.0f - (float)(i - held) / (float)release) : 1.0f;
        lfo += 5.0f / RATE;
        lfo -= floorf(lfo);
        const float vib = 1.0f + 0.006f * dsp_smooth((t - 0.25f) / 0.6f) * sinf(DSP_TAU * lfo);
        const float x = dsp_saw(&phase[0], freq * vib * 0.998f, RATE) +
                        dsp_saw(&phase[1], freq * vib * 1.002f, RATE);
        const float y = biquad_run(&lp, x) * attack * tail * gain;
        mix_put(mix, at, y * 0.85f, y * 0.55f, send);
        at = mix_next(mix, at);
    }
}

/*
 * The glass-harmonica voice that sings under the longer notes of the tune: a
 * nearly pure sine, a breath of second harmonic, a slow vibrato.
 */
static void lead_note(Mix *mix, long start, float beats, int midi, float gain,
                      float send, float pan)
{
    const float freq = dsp_midi_hz((float)midi);
    const int held = (int)(beats * (float)BEAT * 0.95f);
    const int release = (int)(0.5f * RATE);
    const int total = held + release;
    float gl;
    float gr;
    dsp_pan(pan, &gl, &gr);
    float phase = 0.0f;
    float lfo = 0.0f;
    int at = mix_wrap(mix, start);

    for (int i = 0; i < total; i++) {
        const float t = (float)i / RATE;
        const float attack = dsp_smooth(t / 0.07f);
        const float tail = i > held ? dsp_smooth(1.0f - (float)(i - held) / (float)release) : 1.0f;
        lfo += 5.4f / RATE;
        lfo -= floorf(lfo);
        phase += freq * (1.0f + 0.004f * dsp_smooth((t - 0.15f) / 0.5f) * sinf(DSP_TAU * lfo)) / RATE;
        phase -= floorf(phase);
        const float x = sinf(DSP_TAU * phase) + 0.14f * sinf(DSP_TAU * 2.0f * phase);
        const float y = x * attack * tail * gain;
        mix_put(mix, at, y * gl, y * gr, send);
        at = mix_next(mix, at);
    }
}

/*
 * Wind: low band-passed noise that swells and dies in gusts, with an eerie thin
 * whistle riding the strongest of them. Its noise is a function of the position
 * in the loop and the gusts repeat a whole number of times, so it is periodic;
 * the filters run twice around the loop so their state is the same at both ends.
 */
static void render_wind(Mix *mix, float gain)
{
    for (int ch = 0; ch < 2; ch++) {
        const uint32_t salt = ch == 0 ? 0x7A11u : 0x51EDu;
        const float a1 = dsp_onepole_coeff(520.0f, RATE);
        const float a2 = dsp_onepole_coeff(110.0f, RATE);
        float lp1 = 0.0f;
        float lp2 = 0.0f;
        Biquad whistle;
        biquad_bandpass(&whistle, 2300.0f + 140.0f * (float)ch, 22.0f, RATE);
        float *out = ch == 0 ? mix->l : mix->r;

        for (int pass = 0; pass < 2; pass++) {
            for (int n = 0; n < LOOP; n++) {
                const float x = (float)(rng_hash((uint32_t)n * 2654435761u + salt) >> 8) /
                                    8388608.0f - 1.0f;
                lp1 += a1 * (x - lp1);
                lp2 += a2 * (x - lp2);
                const float cycle = (float)n / (float)LOOP;
                const float slow = 0.5f + 0.5f * sinf(DSP_TAU * (2.0f * cycle + 0.17f * (float)ch));
                const float quick = 0.5f + 0.5f * sinf(DSP_TAU * (5.0f * cycle + 0.31f));
                const float gust = 0.20f + 0.80f * slow * slow * (0.55f + 0.45f * quick);
                const float eerie = biquad_run(&whistle, x);
                if (pass == 1) {
                    const float w = ((lp1 - lp2) * gust + 0.55f * eerie * gust * gust * gust) * gain;
                    out[n] += w;
                    mix->send[n] += 0.25f * w;
                }
            }
        }
    }
}

/* ============================================================================
 * The score.
 * ========================================================================== */

typedef struct Chord {
    int bass;       /* the root, low */
    int pad[4];     /* the voicing the strings and choir hold */
    int arp[4];     /* the chord's notes, low to high, for the broken chords */
} Chord;

enum {
    CH_EM, CH_CMAJ7, CH_AM7, CH_B7, CH_G, CH_D_F, CH_EM7, CH_B7SUS, CH_FSM7B5,
    CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_EM]     = { 40, { 52, 55, 59, 64 }, { 64, 67, 71, 76 } },
    [CH_CMAJ7]  = { 36, { 48, 55, 59, 64 }, { 60, 64, 67, 71 } },
    [CH_AM7]    = { 45, { 52, 55, 60, 64 }, { 57, 60, 64, 67 } },
    [CH_B7]     = { 47, { 51, 54, 57, 59 }, { 59, 63, 66, 69 } },
    [CH_G]      = { 43, { 50, 55, 59, 62 }, { 55, 59, 62, 67 } },
    [CH_D_F]    = { 42, { 50, 57, 62, 66 }, { 57, 62, 66, 69 } },
    [CH_EM7]    = { 40, { 52, 55, 59, 62 }, { 64, 67, 71, 74 } },
    [CH_B7SUS]  = { 47, { 52, 57, 59, 66 }, { 59, 64, 66, 69 } },
    [CH_FSM7B5] = { 42, { 52, 57, 60, 66 }, { 57, 60, 64, 66 } }
};

/*
 * One chord a bar. The first eight bars set out the frost (E minor); the next
 * eight lift into G major's light; the last eight come home through the dark of
 * C major and A minor, and end on B7, the dominant, which falls straight back
 * into bar 1's E minor.
 */
static const uint8_t PROGRESSION[BARS] = {
    CH_EM,  CH_EM,    CH_CMAJ7, CH_CMAJ7, CH_AM7,  CH_AM7,     CH_B7,     CH_B7,
    CH_G,   CH_D_F,   CH_EM7,   CH_EM7,   CH_CMAJ7, CH_AM7,    CH_B7SUS,  CH_B7,
    CH_EM,  CH_CMAJ7, CH_EM,    CH_CMAJ7, CH_AM7,  CH_FSM7B5,  CH_B7SUS,  CH_B7
};

/* How much is going on in each bar, 0..1: it climbs to the lift and comes home
 * to where bar 1 begins (bar 24 is bar 1's level, so the loop has no step). */
static const float ENERGY[BARS] = {
    0.45f, 0.45f, 0.50f, 0.50f, 0.55f, 0.55f, 0.62f, 0.62f,
    0.78f, 0.80f, 0.85f, 0.88f, 0.92f, 0.90f, 0.85f, 0.80f,
    0.58f, 0.52f, 0.48f, 0.46f, 0.42f, 0.42f, 0.44f, 0.45f
};

/* How many falling stars a bar gets, on average. */
static const float STARS[BARS] = {
    0.6f, 0.5f, 0.7f, 0.5f, 0.7f, 0.6f, 0.9f, 0.8f,
    1.6f, 1.8f, 1.7f, 2.0f, 2.2f, 2.0f, 1.8f, 1.4f,
    2.4f, 2.6f, 2.2f, 2.0f, 1.4f, 1.0f, 0.8f, 0.7f
};

typedef struct NoteEvent {
    uint8_t bar;        /* 0-based */
    float beat;         /* from the bar's start */
    float beats;        /* its written length */
    uint8_t midi;
} NoteEvent;

/*
 * The tune. Four ideas: a rocking opening figure on B (bar 1); a rising arpeggio
 * answered by a falling run (bars 5-6); a glittering climb through the leading
 * tone of B7 (bars 7-8); and, in the lift, the same shapes turned toward the
 * light, reaching G6. The last phase repeats the opening, quietly and lower,
 * and the final bar's A leans up into the B the loop begins on.
 */
static const NoteEvent MELODY[] = {
    /* the frost */
    { 0, 0.0f, 1.0f, 83 }, { 0, 1.0f, 0.5f, 79 }, { 0, 1.5f, 0.5f, 81 }, { 0, 2.0f, 1.0f, 83 },
    { 1, 0.0f, 2.0f, 88 }, { 1, 2.0f, 1.0f, 86 },
    { 2, 0.0f, 1.0f, 84 }, { 2, 1.0f, 0.5f, 83 }, { 2, 1.5f, 0.5f, 79 }, { 2, 2.0f, 1.0f, 76 },
    { 3, 0.0f, 2.0f, 79 }, { 3, 2.0f, 1.0f, 81 },
    { 4, 0.0f, 1.0f, 81 }, { 4, 1.0f, 1.0f, 84 }, { 4, 2.0f, 1.0f, 88 },
    { 5, 0.0f, 1.0f, 86 }, { 5, 1.0f, 0.5f, 84 }, { 5, 1.5f, 0.5f, 83 }, { 5, 2.0f, 1.0f, 81 },
    { 6, 0.0f, 1.0f, 83 }, { 6, 1.0f, 1.0f, 87 }, { 6, 2.0f, 1.0f, 90 },
    { 7, 0.0f, 1.0f, 90 }, { 7, 1.0f, 1.0f, 87 }, { 7, 2.0f, 1.0f, 83 },
    /* the lift */
    { 8, 0.0f, 1.0f, 79 }, { 8, 1.0f, 1.0f, 83 }, { 8, 2.0f, 1.0f, 86 },
    { 9, 0.0f, 1.0f, 86 }, { 9, 1.0f, 1.0f, 81 }, { 9, 2.0f, 1.0f, 78 },
    { 10, 0.0f, 1.0f, 79 }, { 10, 1.0f, 0.5f, 83 }, { 10, 1.5f, 0.5f, 86 }, { 10, 2.0f, 1.0f, 88 },
    { 11, 0.0f, 2.0f, 88 }, { 11, 2.0f, 1.0f, 86 },
    { 12, 0.0f, 1.0f, 84 }, { 12, 1.0f, 1.0f, 88 }, { 12, 2.0f, 1.0f, 91 },
    { 13, 0.0f, 1.0f, 88 }, { 13, 1.0f, 0.5f, 86 }, { 13, 1.5f, 0.5f, 84 }, { 13, 2.0f, 1.0f, 83 },
    { 14, 0.0f, 1.5f, 88 }, { 14, 1.5f, 1.5f, 83 },
    { 15, 0.0f, 2.0f, 87 }, { 15, 2.0f, 1.0f, 90 },
    /* the hush */
    { 16, 0.0f, 1.0f, 83 }, { 16, 1.0f, 0.5f, 79 }, { 16, 1.5f, 0.5f, 81 }, { 16, 2.0f, 1.0f, 83 },
    { 17, 0.0f, 2.0f, 88 }, { 17, 2.0f, 1.0f, 84 },
    { 18, 0.0f, 1.0f, 79 }, { 18, 1.0f, 0.5f, 76 }, { 18, 1.5f, 0.5f, 78 }, { 18, 2.0f, 1.0f, 79 },
    { 19, 0.0f, 2.0f, 84 },
    { 20, 0.0f, 1.0f, 81 }, { 20, 1.0f, 1.0f, 84 }, { 20, 2.0f, 1.0f, 88 },
    { 21, 0.0f, 1.0f, 84 }, { 21, 1.0f, 1.0f, 81 }, { 21, 2.0f, 1.0f, 78 },
    { 22, 0.0f, 1.0f, 88 }, { 22, 1.0f, 2.0f, 83 },
    { 23, 0.0f, 1.0f, 87 }, { 23, 1.0f, 1.0f, 83 }, { 23, 2.0f, 1.0f, 81 }
};

/* The cello's line under the lift, a chord tone at a time. */
static const NoteEvent CELLO[] = {
    { 8, 0.0f, 2.0f, 55 }, { 8, 2.0f, 1.0f, 59 },
    { 9, 0.0f, 2.0f, 57 }, { 9, 2.0f, 1.0f, 54 },
    { 10, 0.0f, 2.0f, 55 }, { 10, 2.0f, 1.0f, 59 },
    { 11, 0.0f, 2.0f, 62 }, { 11, 2.0f, 1.0f, 59 },
    { 12, 0.0f, 2.0f, 60 }, { 12, 2.0f, 1.0f, 59 },
    { 13, 0.0f, 2.0f, 57 }, { 13, 2.0f, 1.0f, 60 },
    { 14, 0.0f, 3.0f, 64 },
    { 15, 0.0f, 2.0f, 63 }, { 15, 2.0f, 1.0f, 59 }
};

#define COUNT(array) ((int)(sizeof(array) / sizeof((array)[0])))

static long bar_start(int bar)
{
    return (long)bar * BAR;
}

/*
 * A harp sweep: `count` notes of `notes`, `spacing` samples apart, swelling or
 * fading from `gain_from` to `gain_to` while they drift across the stereo field
 * from `pan_from` to `pan_to`.
 */
static void sweep(Mix *mix, Library *lib, long start, const int *notes, int count,
                  int spacing, float gain_from, float gain_to, float pan_from,
                  float pan_to)
{
    for (int k = 0; k < count; k++) {
        const float u = count > 1 ? (float)k / (float)(count - 1) : 0.0f;
        place(mix, start + (long)k * spacing, celesta(lib, notes[k], true),
              GAIN_GLISS * (gain_from + (gain_to - gain_from) * u),
              pan_from + (pan_to - pan_from) * u, 0.7f);
    }
}

static void arrange(Mix *mix, Library *lib, unsigned layers)
{
    Rng rng;
    rng_seed(&rng, 0xC4157u);

    for (int bar = 0; bar < BARS; bar++) {
        const Chord *chord = &CHORDS[PROGRESSION[bar]];
        const float energy = ENERGY[bar];
        const long start = bar_start(bar);
        const bool lift = bar >= 8 && bar < 16;

        /* Strings: a warm bed that opens up and swells with the energy. */
        if (layers & MUSIC_LAYER_PAD) {
            for (int k = 0; k < 4; k++) {
                pad_note(mix, start, chord->pad[k], GAIN_PAD * (0.30f + 1.5f * energy),
                         energy, 0.55f, 1);
            }
        }

        /* Choir: only in the lift, thinning out over the first bars after it. */
        if ((layers & MUSIC_LAYER_CHOIR) && (lift || bar == 16)) {
            static const float pans[3] = { -0.45f, 0.0f, 0.45f };
            for (int k = 0; k < 3; k++) {
                choir_note(mix, start, chord->pad[k + 1] + 12,
                           GAIN_CHOIR * (bar == 16 ? 0.6f : 0.8f + 0.4f * energy),
                           0.85f, 1, pans[k]);
            }
        }

        /* Bass: the root on the downbeat; in the lift it bounces on beat 3. */
        if (layers & MUSIC_LAYER_BASS) {
            place(mix, start, bass(lib, chord->bass), GAIN_BASS * (0.7f + 0.3f * energy),
                  0.0f, 0.12f);
            if (lift) {
                place(mix, start + 2L * BEAT, bass(lib, chord->bass + 12),
                      GAIN_BASS * 0.22f, 0.0f, 0.15f);
            }
        }

        /* The celesta's broken chords: six eighths, up and back down. */
        if (layers & MUSIC_LAYER_ARP) {
            static const int order[6] = { 0, 1, 2, 3, 2, 1 };
            static const float pans[6] = { -0.50f, -0.20f, 0.15f, 0.50f, 0.15f, -0.20f };
            for (int k = 0; k < 6; k++) {
                const float accent = k == 0 ? 1.0f : (k % 2 == 0 ? 0.62f : 0.78f);
                place(mix, start + (long)k * (BEAT / 2),
                      celesta(lib, chord->arp[order[k]], true),
                      GAIN_ARP * (0.35f + 0.75f * energy) * accent, pans[k], 0.50f);
            }
        }

        /* Percussion: a soft waltz of shakers; a kettle drum under the lift; a
         * flurry of sleigh bells to bring in every fourth bar. */
        if (layers & MUSIC_LAYER_PERCUSSION) {
            for (int beat = 1; beat < 3; beat++) {
                place(mix, start + (long)beat * BEAT, shaker(lib, bar * 2 + beat),
                      GAIN_SHAKER * (0.35f + 0.65f * energy) * (beat == 1 ? 1.0f : 0.8f),
                      beat == 1 ? 0.35f : -0.35f, 0.25f);
            }
            if (bar % 4 == 0 || (lift && bar % 2 == 0)) {
                place(mix, start, sleigh(lib), GAIN_SLEIGH * (0.5f + 0.5f * energy),
                      bar % 8 == 0 ? 0.0f : -0.3f, 0.7f);
            }
            if ((lift && bar % 2 == 0) || bar == 16) {
                place(mix, start, drum(lib), GAIN_DRUM * (bar == 16 ? 0.6f : 1.0f),
                      0.0f, 0.4f);
            }
        }
    }

    /* The tune: celesta, with its echoes and (on the longer notes) a sung line. */
    if (layers & (MUSIC_LAYER_MELODY | MUSIC_LAYER_LEAD)) {
        const int echo = BEAT * 3 / 4;      /* a dotted eighth */
        for (int i = 0; i < COUNT(MELODY); i++) {
            const NoteEvent *note = &MELODY[i];
            const float energy = ENERGY[note->bar];
            const long at = bar_start(note->bar) + (long)(note->beat * (float)BEAT);
            const float velocity = (0.40f + 0.70f * energy) * (note->beat == 0.0f ? 1.0f : 0.88f);
            const bool lift = note->bar >= 8 && note->bar < 16;

            if (layers & MUSIC_LAYER_MELODY) {
                place(mix, at, celesta(lib, note->midi, false), GAIN_MELODY * velocity,
                      0.12f, 0.65f);
                static const float echo_gain[3] = { 0.30f, 0.17f, 0.09f };
                static const float echo_pan[3] = { 0.55f, -0.55f, 0.30f };
                for (int e = 0; e < 3; e++) {
                    place(mix, at + (long)(e + 1) * echo, celesta(lib, note->midi, true),
                          GAIN_MELODY * velocity * echo_gain[e], echo_pan[e], 0.8f);
                }
                if (lift) {         /* an octave of shimmer above, in the light */
                    place(mix, at, celesta(lib, note->midi + 12, true),
                          GAIN_MELODY * velocity * 0.22f, -0.15f, 0.8f);
                }
            }
            if ((layers & MUSIC_LAYER_LEAD) && note->beats >= 1.0f) {
                lead_note(mix, at, note->beats, note->midi, GAIN_LEAD * velocity,
                          0.8f, 0.1f);
            }
        }
    }

    /* The cello's counter-melody. */
    if (layers & MUSIC_LAYER_CELLO) {
        for (int i = 0; i < COUNT(CELLO); i++) {
            const NoteEvent *note = &CELLO[i];
            cello_note(mix, bar_start(note->bar) + (long)(note->beat * (float)BEAT),
                       note->beats, note->midi,
                       GAIN_CELLO * (0.6f + 0.5f * ENERGY[note->bar]), 0.5f);
        }
    }

    /* Falling stars (high glass bells at random off-beats, more in the hush) and
     * two harp sweeps: up into the lift, and down as the lift passes. */
    if (layers & MUSIC_LAYER_SPARKLE) {
        for (int bar = 0; bar < BARS; bar++) {
            const Chord *chord = &CHORDS[PROGRESSION[bar]];
            float stars = STARS[bar];
            while (stars > 0.0f) {
                if (rng_float(&rng, 0.0f, 1.0f) < fminf(stars, 1.0f)) {
                    /* A note of the chord, two or three octaves above the arpeggio. */
                    const int midi = chord->arp[rng_range(&rng, 0, 3)] % 12 + 84 +
                                     12 * rng_range(&rng, 0, 1);
                    place(mix, bar_start(bar) + (long)rng_range(&rng, 1, 5) * (BEAT / 2) +
                                   rng_range(&rng, -1500, 1500),
                          glass(lib, midi), GAIN_SPARKLE * rng_float(&rng, 0.35f, 1.0f),
                          rng_float(&rng, -0.85f, 0.85f), 0.85f);
                }
                stars -= 1.0f;
            }
        }
        static const int rising[10] = { 55, 59, 62, 67, 71, 74, 79, 83, 86, 91 };
        static const int falling[11] = { 100, 98, 95, 93, 91, 88, 86, 83, 81, 79, 76 };
        sweep(mix, lib, bar_start(8) - BEAT / 8, rising, 10, 1400, 0.45f, 1.0f, -0.7f, 0.7f);
        sweep(mix, lib, bar_start(16) + BEAT / 8, falling, 11, 2400, 0.8f, 0.3f, 0.7f, -0.7f);
    }
}

/* ============================================================================
 * Reverb: a hall of ice. Eight parallel comb filters into four allpasses on each
 * side (Schroeder/Moorer, as in Freeverb), tuned for a long, bright tail, fed
 * from the mono send after a pre-delay and returned high-passed so the room
 * never rumbles. Run twice around the loop, the second pass kept.
 * ========================================================================== */

/* ============================================================================
 * Mastering: level, glue, limit.
 * ========================================================================== */

/* ============================================================================
 * Public interface.
 * ========================================================================== */

bool music_render_layers(unsigned layers, Music *out)
{
    out->data = NULL;
    out->frames = 0;

    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)LOOP * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, LOOP);

    if (ok) {
        arrange(&mix, lib, layers);
        ok = !lib->failed;
    }
    if (ok) {
        if (layers & MUSIC_LAYER_WIND) {
            render_wind(&mix, GAIN_WIND);
        }
        static const ReverbSpec hall_of_ice = { 1.5f, 0.915f, 0.12f, 0.030f, 0.030f, 230.0f };
        static const MasterSpec master_spec = { TARGET_RMS, 0.26f, 4.5f };
        mix_reverb(&mix, &hall_of_ice, REVERB_WET);
        mix_master(&mix, &master_spec, data);
    }

    mix_free(&mix);
    if (lib != NULL) {
        library_free(lib);
        free(lib);
    }
    if (!ok) {
        free(data);
        return false;
    }
    out->data = data;
    out->frames = LOOP;
    return true;
}

bool music_render(Music *out)
{
    return music_render_layers(MUSIC_LAYER_ALL, out);
}

void music_free(Music *music)
{
    free(music->data);
    music->data = NULL;
    music->frames = 0;
}
