#include "sound/music_map.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_MAP_FRAMES,
    BEAT = MUSIC_MAP_SAMPLES_PER_BEAT,
    BAR = MUSIC_MAP_SAMPLES_PER_BEAT * MUSIC_MAP_BEATS_PER_BAR,
    BARS = MUSIC_MAP_BARS,
    SLOTS = 8,                      /* eighth notes in a bar */
    SECTION_BARS = 8
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_PAD        0.060f
#define GAIN_BASS       0.74f
#define GAIN_STAB       0.30f
#define GAIN_MELODY     0.80f
#define GAIN_BELL       0.34f
#define GAIN_KICK       0.82f
#define GAIN_SNARE      0.46f
#define GAIN_HAT        0.20f
#define GAIN_SHAKER     0.26f

typedef struct Chord {
    uint8_t bass;
    uint8_t tone[4];
} Chord;

enum {
    CH_D, CH_AC, CH_BM, CH_G, CH_EM, CH_DF, CH_A, CH_A7, CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_D] = { 38, { 62, 66, 69, 74 } },
    [CH_AC] = { 49, { 61, 64, 69, 73 } },       /* A over C# */
    [CH_BM] = { 47, { 62, 66, 71, 74 } },
    [CH_G] = { 43, { 59, 62, 67, 71 } },
    [CH_EM] = { 40, { 59, 64, 67, 71 } },
    [CH_DF] = { 42, { 62, 66, 69, 74 } },       /* D over F# */
    [CH_A] = { 45, { 61, 64, 69, 73 } },
    [CH_A7] = { 45, { 61, 64, 67, 69 } },       /* the dominant: back to D */
};

/* The first two eights; the third plays the first again. */
static const uint8_t PROGRESSION[2 * SECTION_BARS] = {
    CH_D, CH_AC, CH_BM, CH_G, CH_D, CH_G, CH_A, CH_A7,
    CH_G, CH_DF, CH_EM, CH_A, CH_G, CH_A, CH_BM, CH_A7
};

/* The tune, an eighth note a slot: a note, 0 for a rest, -1 to hold the last. */
static const int8_t MELODY[2 * SECTION_BARS][SLOTS] = {
    { 74, -1, 78, -1, 81, -1, 78, -1 },
    { 76, -1, 81, -1, 85, -1, 83, 81 },
    { 83, -1, -1, 78, -1, 74, -1, 78 },
    { 79, -1, 83, -1, 79, -1, 74, -1 },
    { 74, -1, 78, -1, 81, -1, 86, -1 },
    { 83, -1, -1, 81, 79, -1, 81, 83 },
    { 85, -1, -1, -1, 83, -1, 81, -1 },
    { 76, -1, -1, -1, 0, 0, 0, 0 },
    { 83, -1, 86, -1, 83, -1, 79, -1 },
    { 81, -1, 78, -1, 81, -1, 86, -1 },
    { 83, -1, -1, 79, -1, 76, -1, 79 },
    { 81, -1, 85, -1, 88, -1, 85, -1 },
    { 86, -1, 83, -1, 79, -1, 83, -1 },
    { 85, -1, 81, -1, 85, -1, 88, -1 },
    { 86, -1, -1, 83, -1, 78, -1, 83 },
    { 85, -1, 83, -1, 81, -1, 76, -1 },
};

typedef struct Library {
    Tone marimba[128];
    Tone bell[128];
    Tone stab[128];
    Tone bass[128];
    Tone kick;
    Tone snare;
    Tone snare_body;
    Tone hat[2];
    Tone shaker;
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->marimba[i].data);
        free(lib->bell[i].data);
        free(lib->stab[i].data);
        free(lib->bass[i].data);
    }
    free(lib->kick.data);
    free(lib->snare.data);
    free(lib->snare_body.data);
    free(lib->hat[0].data);
    free(lib->hat[1].data);
    free(lib->shaker.data);
}

static const Tone *marimba(Library *lib, int midi)
{
    Tone *tone = &lib->marimba[midi];
    if (tone->data == NULL) {
        /* Wooden bars: the note, a hollow overtone two octaves and a bit up, a tick of mallet. */
        static const float ratio[3] = { 1.0f, 3.9f, 9.2f };
        static const float level[3] = { 1.0f, 0.34f, 0.08f };
        static const float decay[3] = { 1.0f, 0.22f, 0.08f };
        const bool ok = kit_additive_tone(tone, dsp_midi_hz((float)midi), 1.8f, 3, ratio, level, decay, 0.55f);
        lib->failed |= !ok;
        if (ok) {
            kit_add_click(tone, 0.06f, 0.003f, 0x3a1u + (uint32_t)midi);
        }
    }
    return tone;
}

static const Tone *bell(Library *lib, int midi)
{
    Tone *tone = &lib->bell[midi];
    if (tone->data == NULL) {
        static const float ratio[4] = { 1.0f, 2.0f, 3.01f, 4.2f };
        static const float level[4] = { 1.0f, 0.5f, 0.22f, 0.12f };
        static const float decay[4] = { 1.0f, 0.6f, 0.35f, 0.2f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 1.6f, 4, ratio, level, decay, 0.6f);
    }
    return tone;
}

static const Tone *stab(Library *lib, int midi)
{
    Tone *tone = &lib->stab[midi];
    if (tone->data == NULL) {
        /* A plucked string: bright at first and gone in a flash. */
        static const float ratio[6] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f };
        static const float level[6] = { 1.0f, 0.6f, 0.4f, 0.28f, 0.16f, 0.08f };
        static const float decay[6] = { 1.0f, 0.5f, 0.32f, 0.2f, 0.14f, 0.1f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 0.7f, 6, ratio, level, decay, 0.22f);
    }
    return tone;
}

static const Tone *bass(Library *lib, int midi)
{
    Tone *tone = &lib->bass[midi];
    if (tone->data == NULL) {
        static const float ratio[3] = { 1.0f, 2.0f, 3.0f };
        static const float level[3] = { 1.0f, 0.5f, 0.2f };
        static const float decay[3] = { 1.0f, 0.4f, 0.2f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 0.9f, 3, ratio, level, decay, 0.34f);
    }
    return tone;
}

static void make_percussion(Library *lib)
{
    lib->failed |= !kit_drum_tone(&lib->kick, 135.0f, 48.0f, 0.04f, 0.45f, 0.12f, 0.10f);
    lib->failed |= !kit_noise_tone(&lib->snare, 0.24f, 1500.0f, 9500.0f, 0.0f, 0.065f, 0x5a1u);
    lib->failed |= !kit_drum_tone(&lib->snare_body, 230.0f, 170.0f, 0.03f, 0.18f, 0.05f, 0.0f);
    lib->failed |= !kit_noise_tone(&lib->hat[0], 0.07f, 7000.0f, 15000.0f, 0.0f, 0.014f, 0x4a1u);
    lib->failed |= !kit_noise_tone(&lib->hat[1], 0.07f, 7500.0f, 15000.0f, 0.0f, 0.020f, 0x4a2u);
    lib->failed |= !kit_noise_tone(&lib->shaker, 0.14f, 4800.0f, 11000.0f, 0.010f, 0.040f, 0x3b1u);
}

/* Where a slot of a bar starts; `sixteenth` shifts it by that many sixteenth notes. */
static long slot_start(int bar, int slot, int sixteenth)
{
    return (long)bar * BAR + (long)slot * BEAT / 2 + (long)sixteenth * BEAT / 4;
}

static void arrange(Mix *mix, Library *lib)
{
    make_percussion(lib);
    for (int bar = 0; bar < BARS; bar++) {
        const int section = bar / SECTION_BARS;         /* 0 A, 1 B, 2 A again */
        const int in_section = bar % SECTION_BARS;
        const int row = (section == 1 ? SECTION_BARS : 0) + in_section;
        const Chord *chord = &CHORDS[PROGRESSION[row]];
        const bool full = section != 0;                 /* the pad, the snare, the shakers */
        const long start = (long)bar * BAR;
        const bool fill = in_section == SECTION_BARS - 1;

        for (int k = 0; k < 4; k++) {
            mix_pad_note(mix, start, chord->tone[k], full ? GAIN_PAD : 0.5f * GAIN_PAD, 0.45f, 0.7f, BAR,
                         (int)(0.35f * RATE));
        }

        /* The bass: root, root, fifth, root. */
        mix_place(mix, slot_start(bar, 0, 0), bass(lib, chord->bass), GAIN_BASS, 0.0f, 0.15f);
        mix_place(mix, slot_start(bar, 3, 0), bass(lib, chord->bass), GAIN_BASS * 0.8f, 0.0f, 0.15f);
        mix_place(mix, slot_start(bar, 4, 0), bass(lib, chord->bass + 7), GAIN_BASS * 0.85f, 0.0f, 0.15f);
        mix_place(mix, slot_start(bar, 6, 0), bass(lib, chord->bass), GAIN_BASS * 0.75f, 0.0f, 0.15f);

        /* The backbeat chords, with the hands of a guitar: a little strum. */
        for (int slot = 2; slot < SLOTS; slot += 4) {
            for (int k = 0; k < 4; k++) {
                mix_place(mix, slot_start(bar, slot, 0) + (long)k * (BEAT / 40), stab(lib, chord->tone[k]),
                          GAIN_STAB, -0.5f + 0.33f * (float)k, 0.35f);
            }
        }

        for (int slot = 0; slot < SLOTS; slot++) {
            const long at = slot_start(bar, slot, 0);
            const int tune = MELODY[row][slot];
            if (tune > 0) {
                mix_place(mix, at, marimba(lib, tune), GAIN_MELODY, 0.08f, 0.45f);
                if (section == 2) {
                    mix_place(mix, at, bell(lib, tune + 12), GAIN_BELL, 0.3f, 0.7f);
                }
            }
            if (full && (slot & 1) != 0) {
                /* Twinkling broken chords, in the bells, on every offbeat. */
                mix_place(mix, at, bell(lib, chord->tone[(slot / 2) % 4] + 12), GAIN_BELL * 0.55f,
                          -0.35f + 0.2f * (float)((slot / 2) % 4), 0.8f);
            }
            mix_place(mix, at, &lib->hat[slot & 1], GAIN_HAT * ((slot & 1) != 0 ? 1.0f : 0.6f), 0.2f, 0.1f);
            if (full && (slot & 1) != 0) {
                mix_place(mix, at, &lib->shaker, GAIN_SHAKER, -0.3f, 0.25f);
            }
        }

        /* Drums: a kick on one and three, the snare on two and four, a fill at the end of every eight. */
        mix_place(mix, slot_start(bar, 0, 0), &lib->kick, GAIN_KICK, 0.0f, 0.1f);
        mix_place(mix, slot_start(bar, 4, 0), &lib->kick, GAIN_KICK * 0.9f, 0.0f, 0.1f);
        if (full) {
            mix_place(mix, slot_start(bar, 7, 0), &lib->kick, GAIN_KICK * 0.6f, 0.0f, 0.1f);
        }
        for (int slot = 2; slot < SLOTS; slot += 4) {
            const bool fills_in = fill && slot == 6;
            if (full || fills_in || slot == 2) {
                const float level = GAIN_SNARE * (full || fills_in ? 1.0f : 0.5f);
                mix_place(mix, slot_start(bar, slot, 0), &lib->snare, level, 0.0f, 0.3f);
                mix_place(mix, slot_start(bar, slot, 0), &lib->snare_body, level * 0.7f, 0.0f, 0.15f);
            }
        }
        if (fill) {
            for (int step = 0; step < 5; step++) {
                const float level = GAIN_SNARE * (0.55f + 0.1f * (float)step);
                mix_place(mix, slot_start(bar, 5, 0) + (long)step * (BEAT / 4), &lib->snare, level, 0.0f, 0.3f);
            }
        }
    }
}

bool music_map_render(Music *out)
{
    out->data = NULL;
    out->frames = 0;

    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)LOOP * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, LOOP);

    if (ok) {
        arrange(&mix, lib);
        ok = !lib->failed;
    }
    if (ok) {
        static const ReverbSpec room = { 1.0f, 0.84f, 0.22f, 0.014f, 0.030f, 220.0f };
        static const MasterSpec master = { 0.115f, 0.27f, 4.5f };
        mix_reverb(&mix, &room, 0.55f);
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
