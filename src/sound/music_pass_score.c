/*
 * music_pass_score.[ch] - The score of Blizzard Pass's two tracks (see music_pass_score.h).
 */
#include "sound/music_pass_score.h"

#include <math.h>
#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_PASS_FRAMES,
    BEAT = MUSIC_PASS_SAMPLES_PER_BEAT,
    BAR = MUSIC_PASS_SAMPLES_PER_BEAT * MUSIC_PASS_BEATS_PER_BAR,
    BARS = MUSIC_PASS_BARS,
    SLOTS = 4                       /* beats in a bar */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_DRONE   0.22f
#define GAIN_PAD     0.085f
#define GAIN_MELODY  0.50f
#define GAIN_WIND    0.36f
#define GAIN_TOLL    0.30f
#define GAIN_TIMP    0.80f
#define GAIN_RATTLE  0.12f
#define GAIN_RUMBLE  0.45f

typedef struct Chord {
    uint8_t tone[4];
} Chord;

enum {
    CH_BM, CH_G, CH_EM, CH_FSM, CH_D, CH_A, CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_BM] = { { 47, 54, 57, 62 } },       /* Bm over its low B */
    [CH_G] = { { 43, 55, 59, 62 } },
    [CH_EM] = { { 40, 55, 59, 64 } },
    [CH_FSM] = { { 42, 54, 57, 61 } },
    [CH_D] = { { 50, 54, 57, 62 } },
    [CH_A] = { { 45, 57, 61, 64 } },
};

static const uint8_t PROGRESSION[BARS] = { CH_BM, CH_G, CH_EM, CH_FSM, CH_BM, CH_D, CH_G, CH_A, CH_BM, CH_G, CH_EM, CH_FSM };

/* A beat a slot: a note, 0 for a rest, -1 to hold the last (a half note is a note and one hold). */
static const int8_t MELODY[BARS][SLOTS] = {
    { 78, -1, 74, -1 },         /* F#5 .. D5: it begins on the first beat */
    { 79, -1, -1, -1 },
    { 76, -1, 74, -1 },
    { 73, -1, -1, 0 },
    { 78, -1, 81, -1 },
    { 79, -1, -1, 76 },
    { 74, -1, -1, -1 },
    { 73, -1, 76, -1 },
    { 78, -1, 74, -1 },
    { 71, -1, -1, -1 },
    { 76, -1, 79, -1 },
    { 78, -1, -1, 0 },
};

typedef struct Library {
    Tone bell[128];
    Tone toll;
    Tone gust[2];
    Tone timp;
    Tone timp_soft;
    Tone rattle;
    Tone rumble;
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->bell[i].data);
    }
    free(lib->toll.data);
    free(lib->gust[0].data);
    free(lib->gust[1].data);
    free(lib->timp.data);
    free(lib->timp_soft.data);
    free(lib->rattle.data);
    free(lib->rumble.data);
}

static const Tone *bell(Library *lib, int midi)
{
    Tone *tone = &lib->bell[midi];
    if (tone->data == NULL) {
        /* A small silver bell: the note and the bright inharmonic partials of a struck cup. */
        static const float ratio[4] = { 1.0f, 2.0f, 2.76f, 5.4f };
        static const float level[4] = { 1.0f, 0.42f, 0.26f, 0.1f };
        static const float decay[4] = { 1.0f, 0.55f, 0.35f, 0.2f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 5.0f, 4, ratio, level, decay, 2.2f);
    }
    return tone;
}

static void make_tones(Library *lib)
{
    static const float ratio[5] = { 1.0f, 2.4f, 3.0f, 4.1f, 6.2f };       /* a big bell, a long way off */
    static const float level[5] = { 1.0f, 0.55f, 0.4f, 0.22f, 0.1f };
    static const float decay[5] = { 1.0f, 0.8f, 0.6f, 0.4f, 0.25f };
    lib->failed |= !kit_additive_tone(&lib->toll, dsp_midi_hz(47.0f), 9.0f, 5, ratio, level, decay, 4.0f);
    lib->failed |= !kit_noise_tone(&lib->gust[0], 7.0f, 160.0f, 1400.0f, 2.6f, 1.6f, 0x91a5u);
    lib->failed |= !kit_noise_tone(&lib->gust[1], 6.0f, 300.0f, 2600.0f, 2.2f, 1.2f, 0x72b3u);
    lib->failed |= !kit_drum_tone(&lib->timp, 92.0f, 52.0f, 0.07f, 0.9f, 0.28f, 0.0f);
    lib->failed |= !kit_drum_tone(&lib->timp_soft, 74.0f, 46.0f, 0.07f, 0.7f, 0.2f, 0.0f);
    lib->failed |= !kit_noise_tone(&lib->rattle, 0.4f, 1800.0f, 6500.0f, 0.0f, 0.04f, 0x5eedu);
    lib->failed |= !kit_noise_tone(&lib->rumble, 12.0f, 24.0f, 120.0f, 4.0f, 3.0f, 0x7071u);
}

/* The drone: B and the F sharp over it, sines of a whole number of cycles in the loop, swelling and sinking with the wind three times. */
static void drone(Mix *mix)
{
    static const struct { int cycles; float level; } partials[] = {
        { 3283, 1.00f },        /* B1 (61.7 Hz) */
        { 3285, 0.50f },        /* a hair sharp of it: it beats */
        { 4919, 0.46f },        /* F#2 */
        { 6566, 0.26f },        /* B2 */
    };
    Rotor rotors[4];
    for (int i = 0; i < 4; i++) {
        rotors[i] = rotor_make((float)partials[i].cycles * RATE / (float)LOOP);
    }
    Rotor swell = rotor_make(3.0f * RATE / (float)LOOP);
    for (int n = 0; n < LOOP; n++) {
        float sum = 0.0f;
        for (int i = 0; i < 4; i++) {
            sum += partials[i].level * rotor_next(&rotors[i]);
        }
        const float level = GAIN_DRONE * (0.72f + 0.28f * rotor_next(&swell));
        mix_put(mix, n, sum * level, sum * level, 0.3f);
    }
}

static void arrange(Mix *mix, Library *lib, bool rolling)
{
    make_tones(lib);
    drone(mix);
    for (int bar = 0; bar < BARS; bar++) {
        const Chord *chord = &CHORDS[PROGRESSION[bar]];
        const long start = (long)bar * BAR;
        for (int k = 0; k < 4; k++) {
            mix_pad_note(mix, start, chord->tone[k], GAIN_PAD, 0.10f, 0.9f, BAR, (int)(1.2f * RATE));
        }
        for (int slot = 0; slot < SLOTS; slot++) {
            const int tune = MELODY[bar][slot];
            if (tune > 0) {
                const long at = start + (long)slot * BEAT;
                mix_place(mix, at, bell(lib, tune), GAIN_MELODY, 0.2f, 0.95f);
                mix_place(mix, at + 3L * BEAT / 2, bell(lib, tune), GAIN_MELODY * 0.3f, -0.5f, 1.0f);      /* its echo, a beat and a half later */
            }
        }
    }
    /* Gusts: long swells of wind noise, panned either way. */
    mix_place(mix, 1L * BAR, &lib->gust[0], GAIN_WIND, -0.5f, 0.5f);
    mix_place(mix, 5L * BAR + BEAT, &lib->gust[1], GAIN_WIND * 0.9f, 0.5f, 0.5f);
    mix_place(mix, 9L * BAR, &lib->gust[0], GAIN_WIND, 0.3f, 0.5f);
    /* A bell tolls far off, three times, on the first beat of bars 3, 7 and 11. */
    for (int bar = 2; bar < BARS; bar += 4) {
        mix_place(mix, (long)bar * BAR, &lib->toll, GAIN_TOLL, -0.3f, 1.0f);
    }
    if (rolling) {
        mix_place(mix, 0, &lib->rumble, GAIN_RUMBLE, 0.0f, 0.4f);
        mix_place(mix, 6L * BAR, &lib->rumble, GAIN_RUMBLE, 0.0f, 0.4f);
        for (int beat = 0; beat < BARS * 4; beat++) {
            const long at = (long)beat * BEAT;
            mix_place(mix, at, beat % 4 == 0 ? &lib->timp : &lib->timp_soft, GAIN_TIMP * (beat % 4 == 0 ? 1.0f : 0.62f), 0.0f, 0.35f);
            mix_place(mix, at + BEAT / 2, &lib->rattle, GAIN_RATTLE * (beat % 2 ? 1.0f : 0.7f), beat % 2 ? 0.4f : -0.4f, 0.3f);
        }
    }
}

bool music_pass_score_render(Music *out, bool rolling)
{
    out->data = NULL;
    out->frames = 0;

    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)LOOP * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, LOOP);

    if (ok) {
        arrange(&mix, lib, rolling);
        ok = !lib->failed;
    }
    if (ok) {
        mix_remove_dc(&mix);
        static const ReverbSpec room = { 1.5f, 0.94f, 0.5f, 0.045f, 0.045f, 130.0f };
        static const MasterSpec master = { 0.092f, 0.24f, 1.2f };
        mix_reverb(&mix, &room, 1.0f);
        mix_master(&mix, &master, data);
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
