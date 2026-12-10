/*
 * music_sky.[ch] - "Afterburner": Aurora Ridge's soundtrack (see music_sky.h).
 */
#include "sound/music_sky.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_SKY_FRAMES,
    BEAT = MUSIC_SKY_SAMPLES_PER_BEAT,
    BAR = MUSIC_SKY_SAMPLES_PER_BEAT * MUSIC_SKY_BEATS_PER_BAR,
    BARS = MUSIC_SKY_BARS,
    SLOTS = 8                       /* eighth notes in a bar */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_GUITAR     0.30f
#define GAIN_BASS       0.60f
#define GAIN_LEAD       0.26f
#define GAIN_PAD        0.035f
#define GAIN_KICK       0.62f
#define GAIN_SNARE      0.46f
#define GAIN_HAT        0.14f
#define GAIN_CRASH      0.30f
#define GAIN_TOM        0.46f

#define DOUBLE_TRACK_DELAY 600          /* samples (14 ms) one guitar is behind the other: the width of two players */

/* Chords: the guitar's root, the bass's root, and four notes for the pad. */
typedef struct Chord {
    uint8_t guitar;
    uint8_t bass;
    uint8_t pad[4];
} Chord;

enum { CH_EM, CH_C, CH_G, CH_D, CHORD_COUNT };

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_EM] = { 40, 28, { 52, 55, 59, 64 } },       /* E minor */
    [CH_C] = { 48, 36, { 52, 55, 60, 64 } },        /* C */
    [CH_G] = { 43, 31, { 55, 59, 62, 67 } },        /* G */
    [CH_D] = { 50, 38, { 54, 57, 62, 66 } },        /* D */
};

static const uint8_t PROGRESSION[BARS] = {
    CH_EM, CH_EM, CH_C, CH_D,       /* the hook */
    CH_EM, CH_EM, CH_C, CH_D,       /* the hook, answered */
    CH_C, CH_G, CH_D, CH_EM,        /* the chorus */
    CH_C, CH_G, CH_D, CH_D          /* the lift, and the flat seven that falls back to Em */
};

/* Bars where the guitars ring open power chords instead of palm-muting (the chorus and the lift). */
static const bool OPEN[BARS] = {
    false, false, false, false, false, false, false, false,
    true, true, true, true, true, true, true, true
};

/* The tune, an eighth note a slot: a note, 0 for a rest, -1 to hold the last. All E natural minor. */
static const int8_t MELODY[BARS][SLOTS] = {
    { 76, -1, 83, -1, 81, -1, 79, -1 },
    { 78, -1, 79, -1, 76, -1, -1, -1 },
    { 84, -1, 83, -1, 79, -1, 84, -1 },
    { 81, -1, 78, -1, 81, -1, 86, -1 },
    { 88, -1, -1, 86, 83, -1, 79, -1 },
    { 83, -1, 86, -1, 88, -1, -1, -1 },
    { 84, -1, 88, -1, 86, -1, 84, -1 },
    { 83, -1, 81, -1, 78, 81, 86, -1 },
    { 88, -1, -1, -1, 86, -1, 84, -1 },
    { 83, -1, -1, -1, 86, -1, -1, -1 },
    { 90, -1, -1, -1, 88, -1, 86, -1 },
    { 88, -1, -1, -1, -1, -1, 83, 86 },
    { 88, -1, 84, -1, 79, -1, 84, -1 },
    { 86, -1, 83, -1, 79, -1, 83, -1 },
    { 90, -1, 86, -1, 81, -1, 86, -1 },
    { 90, -1, -1, -1, 88, -1, 86, 83 },
};

/* The drums, an eighth a slot: kick, snare, and the hats (1 closed, 2 open). */
static const uint8_t KICK[SLOTS] = { 1, 0, 0, 1, 1, 0, 1, 0 };
static const uint8_t SNARE[SLOTS] = { 0, 0, 1, 0, 0, 0, 1, 0 };
static const uint8_t HAT[SLOTS] = { 1, 1, 1, 1, 1, 1, 1, 2 };

/* Where a section begins, and so where a crash rings. */
static const bool CRASH[BARS] = {
    true, false, false, false, false, false, false, false,
    true, false, false, false, true, false, false, false
};

/* The bars that end in a fill of toms and snare instead of the plain backbeat. */
static const bool FILL[BARS] = {
    false, false, false, false, false, false, false, true,
    false, false, false, true, false, false, false, true
};

typedef struct Library {
    Tone chug[128];
    Tone ring[128];
    Tone bass[128];
    Tone lead[128];
    Tone kick;
    Tone snare[2];
    Tone hat[2];
    Tone crash;
    Tone tom[3];
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->chug[i].data);
        free(lib->ring[i].data);
        free(lib->bass[i].data);
        free(lib->lead[i].data);
    }
    free(lib->kick.data);
    for (int i = 0; i < 2; i++) {
        free(lib->snare[i].data);
        free(lib->hat[i].data);
    }
    free(lib->crash.data);
    for (int i = 0; i < 3; i++) {
        free(lib->tom[i].data);
    }
}

/* A palm-muted chug: a short, hard, dark power chord. */
static const Tone *chug(Library *lib, int midi)
{
    Tone *tone = &lib->chug[midi];
    if (tone->data == NULL) {
        lib->failed |= !kit_guitar_tone(tone, dsp_midi_hz((float)midi), 0.22f, 5.0f, 2600.0f, 0.075f);
    }
    return tone;
}

/* A ringing power chord, brighter, held for a bar. */
static const Tone *ring(Library *lib, int midi)
{
    Tone *tone = &lib->ring[midi];
    if (tone->data == NULL) {
        lib->failed |= !kit_guitar_tone(tone, dsp_midi_hz((float)midi), 1.7f, 4.0f, 4200.0f, 0.9f);
    }
    return tone;
}

/* A picked electric bass: a round fundamental with a bite of harmonics, short. */
static const Tone *bass(Library *lib, int midi)
{
    Tone *tone = &lib->bass[midi];
    if (tone->data == NULL) {
        static const float ratio[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
        static const float level[4] = { 1.0f, 0.55f, 0.28f, 0.12f };
        static const float decay[4] = { 1.0f, 0.6f, 0.35f, 0.2f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 0.5f, 4, ratio, level, decay, 0.22f);
        if (!lib->failed) {
            kit_add_click(tone, 0.08f, 0.004f, 0x5b01u + (uint32_t)midi);
        }
    }
    return tone;
}

/* A bright, sustained lead synth: a sawtooth's harmonics, singing for as long as a long note needs. */
static const Tone *lead(Library *lib, int midi)
{
    Tone *tone = &lib->lead[midi];
    if (tone->data == NULL) {
        static const float ratio[6] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f };
        static const float level[6] = { 1.0f, 0.5f, 0.36f, 0.25f, 0.18f, 0.12f };
        static const float decay[6] = { 1.0f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 1.4f, 6, ratio, level, decay, 0.85f);
    }
    return tone;
}

static void make_drums(Library *lib)
{
    lib->failed |= !kit_drum_tone(&lib->kick, 170.0f, 48.0f, 0.04f, 0.35f, 0.10f, 0.10f);
    /* The snare: a tight body and a hiss of noise (two tones struck together) */
    lib->failed |= !kit_drum_tone(&lib->snare[0], 230.0f, 170.0f, 0.03f, 0.18f, 0.06f, 0.0f);
    lib->failed |= !kit_noise_tone(&lib->snare[1], 0.22f, 1500.0f, 9500.0f, 0.0f, 0.075f, 0x5a01u);
    lib->failed |= !kit_noise_tone(&lib->hat[0], 0.08f, 7000.0f, 14500.0f, 0.0f, 0.018f, 0x5a02u);
    lib->failed |= !kit_noise_tone(&lib->hat[1], 0.40f, 6500.0f, 14500.0f, 0.0f, 0.12f, 0x5a03u);
    lib->failed |= !kit_noise_tone(&lib->crash, 2.2f, 3500.0f, 15000.0f, 0.002f, 0.75f, 0x5a04u);
    lib->failed |= !kit_drum_tone(&lib->tom[0], 190.0f, 120.0f, 0.06f, 0.4f, 0.16f, 0.05f);
    lib->failed |= !kit_drum_tone(&lib->tom[1], 150.0f, 92.0f, 0.06f, 0.45f, 0.18f, 0.05f);
    lib->failed |= !kit_drum_tone(&lib->tom[2], 118.0f, 70.0f, 0.06f, 0.5f, 0.2f, 0.05f);
}

static long slot_start(int bar, int slot)
{
    return (long)bar * BAR + (long)slot * BEAT / 2;
}

/* One guitar note played by both guitars: the left and the right, the right a hair behind. */
static void guitar(Mix *mix, long at, const Tone *tone, float gain)
{
    mix_place(mix, at, tone, gain, -0.75f, 0.15f);
    mix_place(mix, at + DOUBLE_TRACK_DELAY, tone, gain, 0.75f, 0.15f);
}

static void play_guitars(Mix *mix, Library *lib, int bar, const Chord *chord)
{
    if (OPEN[bar]) {
        /* Ringing chords on the beat and the push before it, chugging between. */
        guitar(mix, slot_start(bar, 0), ring(lib, chord->guitar), GAIN_GUITAR * 0.85f);
        guitar(mix, slot_start(bar, 3), chug(lib, chord->guitar), GAIN_GUITAR);
        guitar(mix, slot_start(bar, 4), ring(lib, chord->guitar), GAIN_GUITAR * 0.75f);
        guitar(mix, slot_start(bar, 6), chug(lib, chord->guitar), GAIN_GUITAR);
        guitar(mix, slot_start(bar, 7), chug(lib, chord->guitar), GAIN_GUITAR * 0.8f);
        return;
    }
    for (int slot = 0; slot < SLOTS; slot++) {
        const bool accent = slot == 0 || slot == 3 || slot == 6;
        guitar(mix, slot_start(bar, slot), chug(lib, chord->guitar), GAIN_GUITAR * (accent ? 1.0f : 0.62f));
    }
}

static void play_drums(Mix *mix, Library *lib, int bar)
{
    for (int slot = 0; slot < SLOTS; slot++) {
        const long at = slot_start(bar, slot);
        const bool fill = FILL[bar] && slot >= 4;
        if (!fill) {
            if (KICK[slot]) {
                mix_place(mix, at, &lib->kick, GAIN_KICK, 0.0f, 0.1f);
            }
            if (SNARE[slot]) {
                mix_place(mix, at, &lib->snare[0], GAIN_SNARE, 0.0f, 0.3f);
                mix_place(mix, at, &lib->snare[1], GAIN_SNARE, 0.0f, 0.3f);
            }
            if (HAT[slot]) {
                mix_place(mix, at, &lib->hat[HAT[slot] - 1], GAIN_HAT * (slot & 1 ? 0.7f : 1.0f), (slot & 2) ? 0.3f : -0.3f, 0.2f);
            }
            continue;
        }
        /* The fill: the snare and the toms running down, a sixteenth apart in the last two beats. */
        mix_place(mix, at, &lib->snare[0], GAIN_SNARE * 0.9f, 0.0f, 0.3f);
        mix_place(mix, at, &lib->snare[1], GAIN_SNARE * 0.9f, 0.0f, 0.3f);
        mix_place(mix, at + BEAT / 4, &lib->tom[(slot - 4) / 2 % 3], GAIN_TOM, -0.4f + 0.27f * (float)(slot - 4), 0.3f);
        mix_place(mix, at + BEAT / 2 - 1, &lib->kick, GAIN_KICK * 0.7f, 0.0f, 0.1f);
    }
}

static void arrange(Mix *mix, Library *lib)
{
    make_drums(lib);
    for (int bar = 0; bar < BARS; bar++) {
        const Chord *chord = &CHORDS[PROGRESSION[bar]];
        const long start = (long)bar * BAR;

        for (int k = 0; k < 4; k++) {
            mix_pad_note(mix, start, chord->pad[k], GAIN_PAD, 0.5f, 0.6f, BAR, (int)(0.15f * RATE));
        }
        play_guitars(mix, lib, bar, chord);
        play_drums(mix, lib, bar);
        if (CRASH[bar]) {
            mix_place(mix, start, &lib->crash, GAIN_CRASH, 0.35f, 0.5f);
        }
        for (int slot = 0; slot < SLOTS; slot++) {
            /* The bass drives eighths on the root, jumping the octave on the pushes. */
            const int jump = (slot == 3 || slot == 7) ? 12 : 0;
            mix_place(mix, slot_start(bar, slot), bass(lib, chord->bass + jump), GAIN_BASS * (slot & 1 ? 0.7f : 0.9f), 0.0f, 0.1f);

            const int tune = MELODY[bar][slot];
            if (tune > 0) {
                mix_place(mix, slot_start(bar, slot), lead(lib, tune), GAIN_LEAD, 0.05f, 0.5f);
            }
        }
    }
}

bool music_sky_render(Music *out)
{
    out->data = NULL;
    out->frames = 0;

    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)LOOP * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, LOOP);

    if (ok) {
        arrange(&mix, lib);
        mix_remove_dc(&mix);
        ok = !lib->failed;
    }
    if (ok) {
        static const ReverbSpec room = { 1.0f, 0.80f, 0.40f, 0.012f, 0.030f, 260.0f };
        static const MasterSpec master = { 0.115f, 0.24f, 3.0f };
        mix_reverb(&mix, &room, 0.5f);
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
