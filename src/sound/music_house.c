#include "sound/music_house.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_HOUSE_FRAMES,
    BEAT = MUSIC_HOUSE_SAMPLES_PER_BEAT,
    BAR = MUSIC_HOUSE_SAMPLES_PER_BEAT * MUSIC_HOUSE_BEATS_PER_BAR,
    BARS = MUSIC_HOUSE_BARS,
    SLOTS = 8                       /* eighth notes in a bar */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_PAD        0.075f
#define GAIN_BASS       0.60f
#define GAIN_ARP        0.34f
#define GAIN_MELODY     0.80f
#define GAIN_ECHO       0.24f
#define GAIN_DRUM       0.40f
#define GAIN_BRUSH      0.16f

/* A chord: the bass note and four notes in the middle for the pad and the broken chords. */
typedef struct Chord {
    uint8_t bass;
    uint8_t tone[4];
} Chord;

enum {
    CH_G, CH_D6F, CH_C, CH_GB, CH_AM7, CH_D, CH_CADD9, CH_DSUS, CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_G] = { 43, { 55, 59, 62, 66 } },        /* Gmaj7 */
    [CH_D6F] = { 42, { 57, 62, 66, 71 } },      /* D6 over F# */
    [CH_C] = { 48, { 52, 55, 59, 64 } },        /* Cmaj7 */
    [CH_GB] = { 47, { 55, 62, 67, 71 } },       /* G over B */
    [CH_AM7] = { 45, { 57, 60, 64, 67 } },      /* Am7 */
    [CH_D] = { 38, { 57, 62, 66, 69 } },        /* D */
    [CH_CADD9] = { 48, { 52, 55, 60, 62 } },    /* Cadd9 */
    [CH_DSUS] = { 38, { 55, 57, 60, 62 } },     /* D7sus4: it wants to go home to G */
};

static const uint8_t PROGRESSION[BARS] = {
    CH_G, CH_D6F, CH_C, CH_GB, CH_C, CH_G, CH_AM7, CH_D,
    CH_C, CH_GB, CH_C, CH_D6F, CH_G, CH_D6F, CH_CADD9, CH_DSUS
};

/* How much of the arrangement sounds in each bar, 0..1: the first four bars are a quiet start, the B part opens up. */
static const float ENERGY[BARS] = {
    0.55f, 0.6f, 0.65f, 0.7f, 0.8f, 0.85f, 0.85f, 0.9f,
    1.0f, 1.0f, 1.0f, 1.0f, 0.95f, 0.9f, 0.8f, 0.7f
};

/* The tune, an eighth note a slot: a note, 0 for a rest, -1 to hold the last. */
static const int8_t MELODY[BARS][SLOTS] = {
    { 74, -1, -1, -1, 71, -1, 74, -1 },
    { 78, -1, -1, -1, 76, -1, 74, -1 },
    { 76, -1, -1, -1, 72, -1, 76, -1 },
    { 74, -1, -1, -1, -1, -1, 0, 0 },
    { 72, -1, 76, -1, 79, -1, -1, -1 },
    { 78, -1, -1, -1, 74, -1, 71, -1 },
    { 69, -1, 72, -1, 76, -1, 74, -1 },
    { 74, -1, -1, -1, -1, -1, 71, 72 },
    { 76, -1, -1, -1, 79, -1, 76, -1 },
    { 74, -1, -1, -1, 71, -1, 74, -1 },
    { 72, -1, 76, -1, -1, -1, 74, 72 },
    { 71, -1, -1, -1, -1, -1, 0, 0 },
    { 74, -1, 79, -1, -1, -1, 78, -1 },
    { 76, -1, -1, -1, 74, -1, 78, -1 },
    { 79, -1, -1, -1, 76, -1, 72, -1 },
    { 69, -1, 71, -1, 72, -1, -1, -1 },
};

/* Which of a chord's four notes the broken chord plays on each eighth. */
static const uint8_t ARP[SLOTS] = { 0, 1, 2, 3, 2, 1, 2, 1 };

typedef struct Library {
    Tone kalimba[128];
    Tone felt[128];
    Tone bass[128];
    Tone drum;
    Tone brush[2];
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->kalimba[i].data);
        free(lib->felt[i].data);
        free(lib->bass[i].data);
    }
    free(lib->drum.data);
    free(lib->brush[0].data);
    free(lib->brush[1].data);
}

/* The tone at `midi` of a bank, rendered the first time it is wanted. */
static const Tone *kalimba(Library *lib, int midi)
{
    Tone *tone = &lib->kalimba[midi];
    if (tone->data == NULL) {
        /* A tine: the note, and a bright inharmonic ping that dies at once. */
        static const float ratio[3] = { 1.0f, 5.4f, 9.6f };
        static const float level[3] = { 1.0f, 0.22f, 0.07f };
        static const float decay[3] = { 1.0f, 0.12f, 0.05f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 2.4f, 3, ratio, level, decay, 1.3f);
    }
    return tone;
}

static const Tone *felt(Library *lib, int midi)
{
    Tone *tone = &lib->felt[midi];
    if (tone->data == NULL) {
        /* A felt piano: a round fundamental, the overtones soft and short-lived, a muffled thud of the hammer. */
        static const float ratio[5] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f };
        static const float level[5] = { 1.0f, 0.45f, 0.18f, 0.08f, 0.03f };
        static const float decay[5] = { 1.0f, 0.55f, 0.35f, 0.22f, 0.12f };
        const bool ok = kit_additive_tone(tone, dsp_midi_hz((float)midi), 2.2f, 5, ratio, level, decay, 0.9f);
        lib->failed |= !ok;
        if (ok) {
            kit_add_click(tone, 0.05f, 0.004f, 0x5f31u + (uint32_t)midi);
        }
    }
    return tone;
}

static const Tone *bass(Library *lib, int midi)
{
    Tone *tone = &lib->bass[midi];
    if (tone->data == NULL) {
        static const float ratio[3] = { 1.0f, 2.0f, 3.0f };
        static const float level[3] = { 1.0f, 0.32f, 0.08f };
        static const float decay[3] = { 1.0f, 0.6f, 0.3f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 3.4f, 3, ratio, level, decay, 1.4f);
    }
    return tone;
}

static void make_percussion(Library *lib)
{
    lib->failed |= !kit_drum_tone(&lib->drum, 120.0f, 62.0f, 0.05f, 0.5f, 0.14f, 0.05f);
    lib->failed |= !kit_noise_tone(&lib->brush[0], 0.16f, 4200.0f, 9000.0f, 0.012f, 0.045f, 0xb111u);
    lib->failed |= !kit_noise_tone(&lib->brush[1], 0.16f, 3600.0f, 8000.0f, 0.012f, 0.05f, 0xb112u);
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
            mix_pad_note(mix, start, chord->tone[k], GAIN_PAD, 0.25f, 0.9f, BAR, (int)(0.7f * RATE));
        }
        mix_place(mix, start, bass(lib, chord->bass), GAIN_BASS, 0.0f, 0.25f);
        mix_place(mix, start + 2 * BEAT, bass(lib, chord->bass), GAIN_BASS * 0.55f, 0.0f, 0.25f);

        for (int slot = 0; slot < SLOTS; slot++) {
            const int note = chord->tone[ARP[slot]];
            const float pan = -0.45f + 0.15f * (float)(ARP[slot]);
            mix_place(mix, slot_start(bar, slot), felt(lib, note), GAIN_ARP * (0.45f + 0.55f * energy), pan, 0.6f);

            const int tune = MELODY[bar][slot];
            if (tune > 0) {
                mix_place(mix, slot_start(bar, slot), kalimba(lib, tune), GAIN_MELODY, 0.1f, 0.7f);
                /* An echo three eighths behind: soft, on the other side. */
                mix_place(mix, slot_start(bar, slot) + 3L * BEAT / 2, kalimba(lib, tune), GAIN_ECHO, -0.5f, 0.8f);
            }
        }

        /* A frame drum on the downbeat; brushes on the offbeats of every other beat. */
        mix_place(mix, start, &lib->drum, GAIN_DRUM * energy, 0.0f, 0.3f);
        for (int beat = 1; beat < 4; beat += 2) {
            mix_place(mix, start + (long)beat * BEAT, &lib->brush[beat / 2], GAIN_BRUSH * energy,
                      beat == 1 ? 0.35f : -0.35f, 0.4f);
        }
    }
}

bool music_house_render(Music *out)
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
        static const ReverbSpec room = { 1.3f, 0.88f, 0.28f, 0.022f, 0.030f, 200.0f };
        static const MasterSpec master = { 0.105f, 0.26f, 3.0f };
        mix_reverb(&mix, &room, 0.75f);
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
