/*
 * music_village.[ch] - "Sugar Plum Sleigh" (see music_village.h).
 */
#include "sound/music_village.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_VILLAGE_FRAMES,
    BEAT = MUSIC_VILLAGE_SAMPLES_PER_BEAT,
    BAR = MUSIC_VILLAGE_SAMPLES_PER_BEAT * MUSIC_VILLAGE_BEATS_PER_BAR,
    BARS = MUSIC_VILLAGE_BARS,
    SLOTS = 8                       /* eighth notes in a bar */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_PAD        0.060f
#define GAIN_BASS       0.60f
#define GAIN_STAB       0.30f
#define GAIN_MELODY     0.70f
#define GAIN_ECHO       0.20f
#define GAIN_BELLS      0.17f
#define GAIN_RING       0.20f
#define GAIN_WOOD       0.22f

typedef struct Chord {
    uint8_t bass;
    uint8_t tone[4];
} Chord;

enum {
    CH_G, CH_C, CH_D, CH_EM, CH_AM, CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_G] = { 43, { 55, 59, 62, 67 } },        /* G */
    [CH_C] = { 48, { 52, 55, 60, 64 } },        /* C */
    [CH_D] = { 50, { 57, 62, 66, 69 } },        /* D */
    [CH_EM] = { 40, { 55, 59, 64, 67 } },       /* Em */
    [CH_AM] = { 45, { 57, 60, 64, 69 } },       /* Am */
};

static const uint8_t PROGRESSION[BARS] = {
    CH_G, CH_C, CH_G, CH_D, CH_EM, CH_C, CH_D, CH_G,
    CH_C, CH_G, CH_AM, CH_D, CH_EM, CH_C, CH_D, CH_D
};

/* How much of the arrangement sounds in each bar, 0..1: it opens cheerfully and builds. */
static const float ENERGY[BARS] = {
    0.70f, 0.72f, 0.75f, 0.80f, 0.85f, 0.88f, 0.90f, 0.95f,
    1.00f, 1.00f, 0.95f, 1.00f, 0.95f, 0.92f, 0.88f, 0.80f
};

/* The tune, an eighth note a slot: a note, 0 for a rest, -1 to hold the last. All G major (no F natural, no C sharp). */
static const int8_t MELODY[BARS][SLOTS] = {
    { 79, -1, 83, 79, 86, -1, 83, -1 },
    { 84, -1, 83, 84, 88, -1, 84, -1 },
    { 83, -1, 79, 83, 86, -1, 91, -1 },
    { 90, -1, 86, -1, 83, -1, 81, -1 },
    { 88, -1, 86, 88, 91, -1, 88, -1 },
    { 84, -1, 88, 84, 91, -1, 88, -1 },
    { 86, -1, 90, 86, 93, -1, 90, -1 },
    { 91, -1, -1, 79, 83, -1, 86, -1 },
    { 84, -1, 88, -1, 91, -1, 88, 84 },
    { 83, -1, 86, -1, 91, -1, 86, 83 },
    { 81, -1, 84, -1, 88, -1, 84, 81 },
    { 86, -1, 90, -1, 93, -1, 90, 86 },
    { 88, -1, 91, 88, 86, -1, 83, -1 },
    { 84, -1, 88, 84, 79, -1, 84, -1 },
    { 86, -1, 90, 86, 81, -1, 86, -1 },
    { 90, -1, 86, -1, 83, 81, 83, 86 },
};

typedef struct Library {
    Tone glock[128];
    Tone pluck[128];
    Tone bass[128];
    Tone ring[128];
    Tone bells[2];
    Tone wood;
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->glock[i].data);
        free(lib->pluck[i].data);
        free(lib->bass[i].data);
        free(lib->ring[i].data);
    }
    free(lib->bells[0].data);
    free(lib->bells[1].data);
    free(lib->wood.data);
}

static const Tone *glock(Library *lib, int midi)
{
    Tone *tone = &lib->glock[midi];
    if (tone->data == NULL) {
        static const float ratio[4] = { 1.0f, 2.76f, 5.4f, 8.9f };
        static const float level[4] = { 1.0f, 0.34f, 0.14f, 0.05f };
        static const float decay[4] = { 1.0f, 0.28f, 0.14f, 0.07f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 1.6f, 4, ratio, level, decay, 0.7f);
        if (!lib->failed) {
            kit_add_click(tone, 0.06f, 0.003f, 0x7d01u + (uint32_t)midi);
        }
    }
    return tone;
}

static const Tone *pluck(Library *lib, int midi)
{
    Tone *tone = &lib->pluck[midi];
    if (tone->data == NULL) {
        /* The chord's "pah": a short, dry pluck. */
        static const float ratio[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
        static const float level[4] = { 1.0f, 0.45f, 0.2f, 0.08f };
        static const float decay[4] = { 1.0f, 0.4f, 0.25f, 0.15f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 0.5f, 4, ratio, level, decay, 0.16f);
    }
    return tone;
}

static const Tone *bass(Library *lib, int midi)
{
    Tone *tone = &lib->bass[midi];
    if (tone->data == NULL) {
        /* A pizzicato bass: a round note that dies quickly. */
        static const float ratio[3] = { 1.0f, 2.0f, 3.0f };
        static const float level[3] = { 1.0f, 0.28f, 0.07f };
        static const float decay[3] = { 1.0f, 0.5f, 0.25f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 0.9f, 3, ratio, level, decay, 0.32f);
    }
    return tone;
}

/* The sleigh bells' tuned ring on the bar: a cluster of small bells, very high. */
static const Tone *ring(Library *lib, int midi)
{
    Tone *tone = &lib->ring[midi];
    if (tone->data == NULL) {
        static const float ratio[4] = { 1.0f, 2.4f, 3.9f, 5.6f };
        static const float level[4] = { 1.0f, 0.6f, 0.4f, 0.25f };
        static const float decay[4] = { 1.0f, 0.6f, 0.4f, 0.3f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 0.9f, 4, ratio, level, decay, 0.35f);
    }
    return tone;
}

static void make_percussion(Library *lib)
{
    lib->failed |= !kit_noise_tone(&lib->bells[0], 0.14f, 6500.0f, 13000.0f, 0.004f, 0.04f, 0xb611u);
    lib->failed |= !kit_noise_tone(&lib->bells[1], 0.14f, 5800.0f, 12000.0f, 0.004f, 0.045f, 0xb612u);
    lib->failed |= !kit_drum_tone(&lib->wood, 900.0f, 620.0f, 0.01f, 0.1f, 0.025f, 0.12f);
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
            mix_pad_note(mix, start, chord->tone[k], GAIN_PAD, 0.35f, 0.8f, BAR, (int)(0.5f * RATE));
        }
        /* Oom-pah: the root on the first beat and the fifth on the third, the chord on the second and the fourth. */
        mix_place(mix, start, bass(lib, chord->bass), GAIN_BASS, 0.0f, 0.15f);
        mix_place(mix, start + 2 * BEAT, bass(lib, chord->bass + 7), GAIN_BASS * 0.75f, 0.0f, 0.15f);
        for (int beat = 1; beat < 4; beat += 2) {
            for (int k = 1; k < 4; k++) {
                mix_place(mix, start + (long)beat * BEAT, pluck(lib, chord->tone[k] + 12), GAIN_STAB * energy * 0.6f, -0.3f + 0.2f * (float)k, 0.4f);
            }
            mix_place(mix, start + (long)beat * BEAT, &lib->wood, GAIN_WOOD * energy, 0.3f, 0.25f);
        }
        mix_place(mix, start, ring(lib, chord->tone[0] + 36), GAIN_RING * energy, 0.35f, 0.8f);

        for (int slot = 0; slot < SLOTS; slot++) {
            const int tune = MELODY[bar][slot];
            if (tune > 0) {
                mix_place(mix, slot_start(bar, slot), glock(lib, tune), GAIN_MELODY, 0.1f, 0.7f);
                /* A twinkle an eighth and a half behind: soft, on the other side. */
                mix_place(mix, slot_start(bar, slot) + 3L * BEAT / 2, glock(lib, tune + 12), GAIN_ECHO, -0.5f, 0.85f);
            }
            /* The sleigh bells jingle on every eighth, the off-beats a little softer, one hand and then the other. */
            mix_place(mix, slot_start(bar, slot), &lib->bells[slot & 1], GAIN_BELLS * energy * ((slot & 1) ? 0.65f : 1.0f), (slot & 2) ? 0.45f : -0.45f, 0.35f);
        }
    }
}

bool music_village_render(Music *out)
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
        static const ReverbSpec room = { 1.1f, 0.84f, 0.25f, 0.016f, 0.030f, 220.0f };
        static const MasterSpec master = { 0.105f, 0.26f, 4.0f };
        mix_reverb(&mix, &room, 0.6f);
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
