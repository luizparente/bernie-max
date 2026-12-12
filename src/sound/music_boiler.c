/*
 * music_boiler.[ch] - "Boiler Room" (see music_boiler.h).
 */
#include "sound/music_boiler.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_BOILER_FRAMES,
    BEAT = MUSIC_BOILER_SAMPLES_PER_BEAT,
    BAR = MUSIC_BOILER_SAMPLES_PER_BEAT * MUSIC_BOILER_BEATS_PER_BAR,
    BARS = MUSIC_BOILER_BARS,
    SLOTS = 8                       /* eighth notes in a bar */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_PAD        0.065f
#define GAIN_SUB        0.60f
#define GAIN_CHUG       0.38f
#define GAIN_LEAD       0.46f
#define GAIN_KICK       0.50f
#define GAIN_SNARE      0.34f
#define GAIN_HAT        0.12f
#define GAIN_CLANK      0.20f
#define GAIN_ANVIL      0.24f
#define GAIN_STEAM      0.12f

typedef struct Chord {
    uint8_t bass;
    uint8_t tone[4];
} Chord;

enum {
    CH_CM, CH_AB, CH_BB, CH_FM, CH_GM, CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_CM] = { 36, { 55, 60, 63, 67 } },       /* C minor */
    [CH_AB] = { 44, { 56, 60, 63, 68 } },       /* A flat */
    [CH_BB] = { 46, { 58, 62, 65, 70 } },       /* B flat */
    [CH_FM] = { 41, { 53, 56, 60, 65 } },       /* F minor */
    [CH_GM] = { 43, { 55, 58, 62, 67 } },       /* G minor */
};

static const uint8_t PROGRESSION[BARS] = {
    CH_CM, CH_CM, CH_AB, CH_BB, CH_CM, CH_CM, CH_FM, CH_GM,
    CH_AB, CH_BB, CH_CM, CH_CM, CH_FM, CH_GM, CH_AB, CH_BB
};

/* How much of the arrangement sounds in each bar, 0..1: it never lets up. */
static const float ENERGY[BARS] = {
    0.85f, 0.90f, 0.90f, 0.95f, 0.95f, 1.00f, 1.00f, 1.00f,
    1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f
};

/* The riff, an eighth note a slot: a note, 0 for a rest, -1 to hold the last. All C minor (C D Eb F G Ab Bb). */
static const int8_t MELODY[BARS][SLOTS] = {
    { 72, -1, 75, -1, 77, -1, 75, -1 },
    { 72, -1, -1, -1, 79, -1, -1, -1 },
    { 80, -1, 77, -1, 75, -1, 77, -1 },
    { 82, -1, 79, -1, 77, -1, -1, -1 },
    { 72, -1, 75, -1, 79, -1, 75, -1 },
    { 77, -1, 75, -1, 72, -1, -1, -1 },
    { 77, -1, 80, -1, 84, -1, 80, -1 },
    { 82, -1, 79, -1, 74, -1, 79, -1 },
    { 80, -1, 84, -1, 87, -1, 84, -1 },
    { 82, -1, 86, -1, 89, -1, 86, -1 },
    { 84, -1, 79, -1, 75, -1, 79, -1 },
    { 72, -1, -1, -1, 75, -1, 77, -1 },
    { 80, -1, 77, -1, 72, -1, 77, -1 },
    { 79, -1, 82, -1, 86, -1, 82, -1 },
    { 87, -1, 84, -1, 80, -1, 84, -1 },
    { 82, -1, -1, -1, 79, -1, 77, 75 },
};

typedef struct Library {
    Tone lead[128];
    Tone sub[128];
    Tone chug[128];
    Tone kick;
    Tone snare[2];
    Tone hat;
    Tone clank;
    Tone anvil;
    Tone steam;
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->lead[i].data);
        free(lib->sub[i].data);
        free(lib->chug[i].data);
    }
    free(lib->kick.data);
    free(lib->snare[0].data);
    free(lib->snare[1].data);
    free(lib->hat.data);
    free(lib->clank.data);
    free(lib->anvil.data);
    free(lib->steam.data);
}

/* The riff's guitar: an overdriven, cutting lead. */
static const Tone *lead(Library *lib, int midi)
{
    Tone *tone = &lib->lead[midi];
    if (tone->data == NULL) {
        lib->failed |= !kit_guitar_tone(tone, dsp_midi_hz((float)midi), 0.7f, 4.0f, 4200.0f, 0.3f);
    }
    return tone;
}

static const Tone *sub(Library *lib, int midi)
{
    Tone *tone = &lib->sub[midi];
    if (tone->data == NULL) {
        static const float ratio[3] = { 1.0f, 2.0f, 3.0f };
        static const float level[3] = { 1.0f, 0.5f, 0.2f };
        static const float decay[3] = { 1.0f, 0.6f, 0.3f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 1.2f, 3, ratio, level, decay, 0.5f);
    }
    return tone;
}

/* The chug: a palm-muted, overdriven low note. */
static const Tone *chug(Library *lib, int midi)
{
    Tone *tone = &lib->chug[midi];
    if (tone->data == NULL) {
        lib->failed |= !kit_guitar_tone(tone, dsp_midi_hz((float)midi), 0.22f, 5.0f, 1800.0f, 0.075f);
    }
    return tone;
}

static void make_percussion(Library *lib)
{
    lib->failed |= !kit_drum_tone(&lib->kick, 160.0f, 46.0f, 0.045f, 0.4f, 0.11f, 0.09f);
    lib->failed |= !kit_drum_tone(&lib->snare[0], 240.0f, 170.0f, 0.03f, 0.18f, 0.06f, 0.0f);
    lib->failed |= !kit_noise_tone(&lib->snare[1], 0.2f, 1600.0f, 9500.0f, 0.0f, 0.07f, 0xb011u);
    lib->failed |= !kit_noise_tone(&lib->hat, 0.07f, 7000.0f, 14500.0f, 0.0f, 0.016f, 0xb012u);
    lib->failed |= !kit_noise_tone(&lib->clank, 0.3f, 1900.0f, 7800.0f, 0.001f, 0.1f, 0xb013u);
    static const float ratio[4] = { 1.0f, 2.76f, 5.4f, 8.9f };
    static const float level[4] = { 1.0f, 0.6f, 0.4f, 0.2f };
    static const float decay[4] = { 1.0f, 0.5f, 0.3f, 0.2f };
    lib->failed |= !kit_additive_tone(&lib->anvil, dsp_midi_hz(67.0f), 1.0f, 4, ratio, level, decay, 0.4f);
    lib->failed |= !kit_noise_tone(&lib->steam, 0.5f, 4000.0f, 12500.0f, 0.04f, 0.2f, 0xb014u);
}

static long slot_start(int bar, int slot)
{
    return (long)bar * BAR + (long)slot * BEAT / 2;
}

static void arrange(Mix *mix, Library *lib)
{
    make_percussion(lib);
    for (int bar = 0; bar < BARS; bar++) {
        const Chord *chord = &CHORDS[PROGRESSION[bar]];
        const float energy = ENERGY[bar];
        const long start = (long)bar * BAR;

        for (int k = 0; k < 4; k++) {
            mix_pad_note(mix, start, chord->tone[k], GAIN_PAD, 0.2f, 0.9f, BAR, (int)(0.6f * RATE));
        }
        mix_place(mix, start, sub(lib, chord->bass + 12), GAIN_SUB, 0.0f, 0.1f);
        mix_place(mix, start + 2 * BEAT, sub(lib, chord->bass + 12), GAIN_SUB * 0.8f, 0.0f, 0.1f);
        for (int beat = 0; beat < 4; beat++) {
            mix_place(mix, start + (long)beat * BEAT, &lib->kick, GAIN_KICK * energy, 0.0f, 0.1f);
        }
        mix_place(mix, start + BEAT, &lib->snare[0], GAIN_SNARE * energy, 0.0f, 0.3f);
        mix_place(mix, start + BEAT, &lib->snare[1], GAIN_SNARE * energy, 0.0f, 0.3f);
        mix_place(mix, start + 3 * BEAT, &lib->snare[0], GAIN_SNARE * energy, 0.0f, 0.3f);
        mix_place(mix, start + 3 * BEAT, &lib->snare[1], GAIN_SNARE * energy, 0.0f, 0.3f);
        mix_place(mix, start + 2 * BEAT + BEAT / 2, &lib->clank, GAIN_CLANK * energy, 0.3f, 0.5f);
        mix_place(mix, start + 3 * BEAT + BEAT / 2, &lib->anvil, GAIN_ANVIL * energy * ((bar & 1) ? 0.6f : 1.0f), 0.0f, 0.6f);
        if (bar % 2 == 1) {
            mix_place(mix, start + 3 * BEAT + BEAT / 2, &lib->steam, GAIN_STEAM, -0.3f, 0.5f);       /* a gust of steam before the next bar */
        }

        for (int slot = 0; slot < SLOTS; slot++) {
            const bool rest = bar % 4 == 3 && slot >= 7;
            if (!rest) {
                mix_place(mix, slot_start(bar, slot), chug(lib, chord->bass + 12), GAIN_CHUG * energy * ((slot & 1) ? 0.55f : 1.0f), 0.0f, 0.15f);
            }
            mix_place(mix, slot_start(bar, slot), &lib->hat, GAIN_HAT * ((slot & 1) ? 0.6f : 1.0f), (slot & 2) ? 0.4f : -0.4f, 0.3f);
            const int tune = MELODY[bar][slot];
            if (tune > 0) {
                mix_place(mix, slot_start(bar, slot), lead(lib, tune), GAIN_LEAD, 0.15f, 0.5f);
            }
        }
    }
}

bool music_boiler_render(Music *out)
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
        static const ReverbSpec room = { 1.2f, 0.86f, 0.3f, 0.018f, 0.030f, 220.0f };
        static const MasterSpec master = { 0.105f, 0.26f, 3.5f };
        mix_reverb(&mix, &room, 0.7f);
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
