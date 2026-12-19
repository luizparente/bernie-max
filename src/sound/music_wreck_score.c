/*
 * music_wreck_score.[ch] - The score of the Icebound Wreck's two tracks (see music_wreck_score.h).
 */
#include "sound/music_wreck_score.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_WRECK_FRAMES,
    BEAT = MUSIC_WRECK_SAMPLES_PER_BEAT,
    BAR = MUSIC_WRECK_SAMPLES_PER_BEAT * MUSIC_WRECK_BEATS_PER_BAR,
    BARS = MUSIC_WRECK_BARS,
    SLOTS = 6                       /* eighth notes in a bar of 6/8 */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_PAD     0.075f
#define GAIN_BASS    0.55f
#define GAIN_REED    0.40f
#define GAIN_MUSETTE 0.30f
#define GAIN_CREAK   0.30f
#define GAIN_TOLL    0.32f
#define GAIN_THUMP   0.30f
#define GAIN_BOOM    0.85f
#define GAIN_RATTLE  0.16f

typedef struct Chord {
    uint8_t bass;
    uint8_t tone[4];
} Chord;

enum {
    CH_DM, CH_BB, CH_A, CH_GM, CH_F, CH_C, CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_DM] = { 38, { 50, 57, 62, 65 } },       /* D minor */
    [CH_BB] = { 34, { 46, 53, 58, 62 } },       /* B flat */
    [CH_A] = { 33, { 45, 52, 57, 61 } },        /* A (the dominant, with its C sharp) */
    [CH_GM] = { 31, { 43, 50, 55, 58 } },       /* G minor */
    [CH_F] = { 41, { 53, 57, 60, 65 } },        /* F */
    [CH_C] = { 36, { 48, 55, 60, 64 } },        /* C */
};

static const uint8_t PROGRESSION[BARS] = {
    CH_DM, CH_DM, CH_BB, CH_A, CH_DM, CH_GM, CH_A, CH_A,
    CH_F, CH_C, CH_BB, CH_A, CH_GM, CH_DM, CH_A, CH_DM
};

/* The tune, an eighth a slot: a note, 0 for a rest, -1 to hold the last. */
static const int8_t MELODY[BARS][SLOTS] = {
    { 74, -1, -1, 77, -1, 76 },
    { 74, -1, -1, 69, -1, -1 },
    { 70, -1, 74, 77, -1, -1 },
    { 76, -1, -1, 73, -1, 76 },
    { 77, -1, -1, 81, -1, 77 },
    { 79, -1, 77, 74, -1, -1 },
    { 73, -1, 76, 81, -1, -1 },
    { 76, -1, -1, 73, -1, -1 },
    { 77, -1, -1, 81, -1, 84 },
    { 79, -1, -1, 76, -1, 72 },
    { 74, -1, 77, 82, -1, -1 },
    { 81, -1, -1, 76, -1, 73 },
    { 74, -1, 79, 82, -1, 79 },
    { 77, -1, -1, 74, -1, -1 },
    { 76, -1, 73, 69, -1, 73 },
    { 74, -1, -1, -1, -1, -1 },
};

typedef struct Library {
    Tone reed[128];
    Tone musette[128];
    Tone bass[128];
    Tone creak[2];
    Tone toll;
    Tone thump;
    Tone boom;
    Tone rattle[2];
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->reed[i].data);
        free(lib->musette[i].data);
        free(lib->bass[i].data);
    }
    free(lib->creak[0].data);
    free(lib->creak[1].data);
    free(lib->toll.data);
    free(lib->thump.data);
    free(lib->boom.data);
    free(lib->rattle[0].data);
    free(lib->rattle[1].data);
}

/* A reed: a buzzing run of harmonics (an accordion's), which sing a while and die slowly. `detune` is the second reed's, a little sharp. */
static const Tone *reed(Library *lib, Tone *slot, int midi, float detune)
{
    if (slot->data == NULL) {
        static const float ratio[6] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 7.0f };
        static const float level[6] = { 1.0f, 0.85f, 0.55f, 0.4f, 0.25f, 0.12f };
        static const float decay[6] = { 1.0f, 1.0f, 0.9f, 0.8f, 0.7f, 0.6f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi) * detune, 1.6f, 6, ratio, level, decay, 0.8f);
    }
    return slot;
}

static const Tone *bass(Library *lib, int midi)
{
    Tone *tone = &lib->bass[midi];
    if (tone->data == NULL) {
        static const float ratio[3] = { 1.0f, 2.0f, 3.0f };
        static const float level[3] = { 1.0f, 0.4f, 0.12f };
        static const float decay[3] = { 1.0f, 0.5f, 0.3f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 1.4f, 3, ratio, level, decay, 0.5f);
    }
    return tone;
}

static void make_tones(Library *lib)
{
    static const float ratio[5] = { 1.0f, 2.4f, 3.0f, 4.1f, 6.2f };       /* a ship's bell: brass, with its sour partials */
    static const float level[5] = { 1.0f, 0.55f, 0.4f, 0.22f, 0.1f };
    static const float decay[5] = { 1.0f, 0.8f, 0.6f, 0.4f, 0.25f };
    lib->failed |= !kit_additive_tone(&lib->toll, dsp_midi_hz(55.0f), 6.0f, 5, ratio, level, decay, 2.6f);
    lib->failed |= !kit_noise_tone(&lib->creak[0], 3.0f, 140.0f, 900.0f, 1.1f, 0.9f, 0xc4ea1u);
    lib->failed |= !kit_noise_tone(&lib->creak[1], 2.4f, 220.0f, 1300.0f, 0.9f, 0.7f, 0xc4ea2u);
    lib->failed |= !kit_drum_tone(&lib->thump, 96.0f, 54.0f, 0.06f, 0.5f, 0.12f, 0.0f);
    lib->failed |= !kit_drum_tone(&lib->boom, 88.0f, 34.0f, 0.09f, 1.1f, 0.3f, 0.02f);
    lib->failed |= !kit_noise_tone(&lib->rattle[0], 0.2f, 1800.0f, 7000.0f, 0.0f, 0.05f, 0x5a4e1u);
    lib->failed |= !kit_noise_tone(&lib->rattle[1], 0.2f, 2400.0f, 8000.0f, 0.0f, 0.04f, 0x5a4e2u);
}

static long slot_start(int bar, int slot)
{
    return (long)bar * BAR + (long)slot * BEAT / 3;
}

static void arrange(Mix *mix, Library *lib, bool guns)
{
    make_tones(lib);
    for (int bar = 0; bar < BARS; bar++) {
        const Chord *chord = &CHORDS[PROGRESSION[bar]];
        const long start = (long)bar * BAR;

        for (int k = 0; k < 4; k++) {
            mix_pad_note(mix, start, chord->tone[k], GAIN_PAD, 0.12f, 0.9f, BAR, (int)(0.7f * RATE));
        }
        /* The sway: the bass on the first and the fourth eighth, the root then the fifth. */
        mix_place(mix, start, bass(lib, chord->bass), GAIN_BASS, 0.0f, 0.2f);
        mix_place(mix, slot_start(bar, 3), bass(lib, chord->bass + 7), GAIN_BASS * 0.7f, 0.0f, 0.2f);
        mix_place(mix, start, &lib->thump, GAIN_THUMP * (guns ? 1.3f : 0.7f), 0.0f, 0.2f);
        mix_place(mix, slot_start(bar, 3), &lib->thump, GAIN_THUMP * (guns ? 1.0f : 0.45f), 0.0f, 0.2f);

        for (int slot = 0; slot < SLOTS; slot++) {
            const int tune = MELODY[bar][slot];
            if (tune > 0) {
                const long at = slot_start(bar, slot);
                const float forward = guns ? 1.2f : 1.0f;
                mix_place(mix, at, reed(lib, &lib->reed[tune], tune, 1.0f), GAIN_REED * forward, -0.15f, 0.7f);
                mix_place(mix, at, reed(lib, &lib->musette[tune], tune, 1.0045f), GAIN_MUSETTE * forward, 0.2f, 0.7f);      /* the second reed, a hair sharp: it shimmers */
            }
            if (guns) {
                mix_place(mix, slot_start(bar, slot), &lib->rattle[slot & 1], GAIN_RATTLE * (slot % 3 == 0 ? 1.0f : 0.6f), (slot & 1) ? 0.35f : -0.35f, 0.3f);
            }
        }
        if (guns) {
            mix_place(mix, start, &lib->boom, GAIN_BOOM, 0.0f, 0.5f);
        }
        if (bar % 4 == 2) {                                                     /* a long groan of the hull, left and right by turns */
            mix_place(mix, start + BEAT / 2, &lib->creak[(bar / 4) & 1], GAIN_CREAK, (bar / 4) & 1 ? 0.5f : -0.5f, 0.5f);
        }
        if (bar == 3 || bar == 11) {                                            /* the ship's bell tolls */
            mix_place(mix, start + BEAT, &lib->toll, GAIN_TOLL, -0.2f, 1.0f);
        }
    }
}

bool music_wreck_score_render(Music *out, bool guns)
{
    out->data = NULL;
    out->frames = 0;

    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)LOOP * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, LOOP);

    if (ok) {
        arrange(&mix, lib, guns);
        ok = !lib->failed;
    }
    if (ok) {
        mix_remove_dc(&mix);
        static const ReverbSpec room = { 1.3f, 0.88f, 0.4f, 0.03f, 0.04f, 160.0f };
        static const MasterSpec master = { 0.100f, 0.26f, 2.0f };
        mix_reverb(&mix, &room, 0.9f);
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
