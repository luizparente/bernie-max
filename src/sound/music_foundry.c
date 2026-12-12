/*
 * music_foundry.[ch] - "Caramel Foundry" (see music_foundry.h).
 */
#include "sound/music_foundry.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_FOUNDRY_FRAMES,
    BEAT = MUSIC_FOUNDRY_SAMPLES_PER_BEAT,
    BAR = MUSIC_FOUNDRY_SAMPLES_PER_BEAT * MUSIC_FOUNDRY_BEATS_PER_BAR,
    BARS = MUSIC_FOUNDRY_BARS,
    SLOTS = 8                       /* eighth notes in a bar */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_PAD        0.075f
#define GAIN_SUB        0.62f
#define GAIN_CHUG       0.40f
#define GAIN_MELODY     0.55f
#define GAIN_KICK       0.50f
#define GAIN_CLANK      0.20f
#define GAIN_ANVIL      0.26f
#define GAIN_BELLS      0.05f

typedef struct Chord {
    uint8_t bass;           /* the sub's note, and the chug's, the same pitch class an octave up */
    uint8_t tone[4];
} Chord;

enum {
    CH_FSM, CH_D, CH_E, CH_CSM, CH_BM, CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_FSM] = { 30, { 57, 61, 66, 69 } },      /* F# minor */
    [CH_D] = { 38, { 57, 62, 66, 69 } },        /* D */
    [CH_E] = { 40, { 56, 59, 64, 68 } },        /* E */
    [CH_CSM] = { 37, { 56, 61, 64, 68 } },      /* C# minor */
    [CH_BM] = { 35, { 59, 62, 66, 71 } },       /* B minor */
};

static const uint8_t PROGRESSION[BARS] = {
    CH_FSM, CH_FSM, CH_D, CH_E, CH_FSM, CH_FSM, CH_D, CH_CSM,
    CH_BM, CH_D, CH_E, CH_E, CH_FSM, CH_D, CH_CSM, CH_E
};

/* How much of the arrangement sounds in each bar, 0..1: it never lets up, and leans in at the end. */
static const float ENERGY[BARS] = {
    0.80f, 0.85f, 0.90f, 0.90f, 0.95f, 0.95f, 1.00f, 1.00f,
    0.90f, 0.95f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f
};

/* The tune, an eighth note a slot: a note, 0 for a rest, -1 to hold the last. All F sharp minor (F# G# A B C# D E). */
static const int8_t MELODY[BARS][SLOTS] = {
    { 78, -1, -1, -1, 73, -1, -1, -1 },
    { 76, -1, 73, -1, 69, -1, -1, -1 },
    { 74, -1, -1, -1, 78, -1, 76, -1 },
    { 76, -1, -1, -1, 80, -1, -1, -1 },
    { 78, -1, -1, 81, 78, -1, -1, -1 },
    { 76, -1, 73, -1, 76, -1, 80, -1 },
    { 74, -1, 78, -1, 81, -1, 78, -1 },
    { 80, -1, -1, -1, 76, -1, -1, -1 },
    { 71, -1, 74, -1, 78, -1, 74, -1 },
    { 74, -1, 78, -1, 81, -1, -1, -1 },
    { 76, -1, 80, -1, 83, -1, 80, -1 },
    { 80, -1, -1, -1, 76, -1, 73, -1 },
    { 78, -1, -1, 81, 85, -1, 81, -1 },
    { 78, -1, 74, -1, 69, -1, 74, -1 },
    { 80, -1, 76, -1, 73, -1, 76, -1 },
    { 76, -1, 80, -1, 78, -1, -1, -1 },
};

typedef struct Library {
    Tone bell[128];
    Tone sub[128];
    Tone chug[128];
    Tone kick;
    Tone clank;
    Tone anvil;
    Tone bells[2];
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->bell[i].data);
        free(lib->sub[i].data);
        free(lib->chug[i].data);
    }
    free(lib->kick.data);
    free(lib->clank.data);
    free(lib->anvil.data);
    free(lib->bells[0].data);
    free(lib->bells[1].data);
}

/* The tune's low tolling bell: a struck bar with a long ring and a hollow, dark tone. */
static const Tone *bell(Library *lib, int midi)
{
    Tone *tone = &lib->bell[midi];
    if (tone->data == NULL) {
        static const float ratio[4] = { 1.0f, 2.0f, 2.76f, 5.4f };
        static const float level[4] = { 1.0f, 0.5f, 0.3f, 0.12f };
        static const float decay[4] = { 1.0f, 0.7f, 0.35f, 0.15f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 2.2f, 4, ratio, level, decay, 1.0f);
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
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 1.4f, 3, ratio, level, decay, 0.5f);
    }
    return tone;
}

/* The chug: a palm-muted, overdriven low note. */
static const Tone *chug(Library *lib, int midi)
{
    Tone *tone = &lib->chug[midi];
    if (tone->data == NULL) {
        lib->failed |= !kit_guitar_tone(tone, dsp_midi_hz((float)midi), 0.26f, 5.0f, 1500.0f, 0.085f);
    }
    return tone;
}

static void make_percussion(Library *lib)
{
    lib->failed |= !kit_drum_tone(&lib->kick, 150.0f, 45.0f, 0.05f, 0.45f, 0.13f, 0.08f);
    lib->failed |= !kit_noise_tone(&lib->clank, 0.3f, 1800.0f, 7500.0f, 0.001f, 0.1f, 0xc311u);
    static const float ratio[4] = { 1.0f, 2.76f, 5.4f, 8.9f };
    static const float level[4] = { 1.0f, 0.6f, 0.4f, 0.2f };
    static const float decay[4] = { 1.0f, 0.5f, 0.3f, 0.2f };
    lib->failed |= !kit_additive_tone(&lib->anvil, dsp_midi_hz(66.0f), 1.2f, 4, ratio, level, decay, 0.45f);
    lib->failed |= !kit_noise_tone(&lib->bells[0], 0.14f, 6500.0f, 12000.0f, 0.004f, 0.05f, 0xc312u);
    lib->failed |= !kit_noise_tone(&lib->bells[1], 0.14f, 5800.0f, 11000.0f, 0.004f, 0.05f, 0xc313u);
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
            mix_pad_note(mix, start, chord->tone[k], GAIN_PAD, 0.18f, 0.9f, BAR, (int)(0.6f * RATE));
        }
        mix_place(mix, start, sub(lib, chord->bass + 12), GAIN_SUB, 0.0f, 0.1f);
        mix_place(mix, start + 2 * BEAT, sub(lib, chord->bass + 12), GAIN_SUB * 0.8f, 0.0f, 0.1f);
        mix_place(mix, start + 2 * BEAT + BEAT / 2, sub(lib, chord->bass + 19), GAIN_SUB * 0.4f, 0.0f, 0.1f);
        for (int beat = 0; beat < 4; beat++) {
            mix_place(mix, start + (long)beat * BEAT, &lib->kick, GAIN_KICK * energy, 0.0f, 0.1f);
        }
        mix_place(mix, start + BEAT, &lib->clank, GAIN_CLANK * energy, 0.3f, 0.5f);
        mix_place(mix, start + 3 * BEAT, &lib->clank, GAIN_CLANK * energy, -0.3f, 0.5f);
        mix_place(mix, start + 3 * BEAT + BEAT / 2, &lib->anvil, GAIN_ANVIL * energy * ((bar & 1) ? 0.6f : 1.0f), 0.0f, 0.7f);

        for (int slot = 0; slot < SLOTS; slot++) {
            /* The chug rides the eighths, the off-beats softer; it rests where the anvil rings. */
            const bool rest = bar % 4 == 3 && slot >= 7;
            if (!rest) {
                mix_place(mix, slot_start(bar, slot), chug(lib, chord->bass + 12), GAIN_CHUG * energy * ((slot & 1) ? 0.55f : 1.0f), 0.0f, 0.15f);
            }
            const int tune = MELODY[bar][slot];
            if (tune > 0) {
                mix_place(mix, slot_start(bar, slot), bell(lib, tune), GAIN_MELODY, 0.15f, 0.9f);
            }
            if ((slot & 1) == 0) {
                mix_place(mix, slot_start(bar, slot), &lib->bells[(slot >> 1) & 1], GAIN_BELLS, (slot & 2) ? 0.5f : -0.5f, 0.6f);
            }
        }
    }
}

bool music_foundry_render(Music *out)
{
    out->data = NULL;
    out->frames = 0;

    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)LOOP * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, LOOP);

    if (ok) {
        arrange(&mix, lib);
        mix_remove_dc(&mix);                    /* (the kicks begin at zero and leave a standing offset) */
        ok = !lib->failed;
    }
    if (ok) {
        static const ReverbSpec room = { 1.4f, 0.88f, 0.4f, 0.02f, 0.030f, 200.0f };
        static const MasterSpec master = { 0.105f, 0.26f, 3.0f };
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
