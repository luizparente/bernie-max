#include "sound/music_lake.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_LAKE_FRAMES,
    BEAT = MUSIC_LAKE_SAMPLES_PER_BEAT,
    BAR = MUSIC_LAKE_SAMPLES_PER_BEAT * MUSIC_LAKE_BEATS_PER_BAR,
    BARS = MUSIC_LAKE_BARS,
    SLOTS = 8                       /* eighth notes in a bar */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_PAD        0.070f
#define GAIN_BASS       0.58f
#define GAIN_ARP        0.30f
#define GAIN_MELODY     0.72f
#define GAIN_ECHO       0.22f
#define GAIN_KICK       0.34f
#define GAIN_SHAKER     0.13f

typedef struct Chord {
    uint8_t bass;
    uint8_t tone[4];
} Chord;

enum {
    CH_D, CH_A, CH_BM, CH_G, CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_D] = { 38, { 57, 62, 66, 69 } },        /* D */
    [CH_A] = { 45, { 57, 61, 64, 69 } },        /* A */
    [CH_BM] = { 47, { 59, 62, 66, 71 } },       /* Bm */
    [CH_G] = { 43, { 55, 59, 62, 66 } },        /* Gmaj7 */
};

static const uint8_t PROGRESSION[BARS] = {
    CH_D, CH_A, CH_BM, CH_G, CH_D, CH_A, CH_G, CH_A,
    CH_BM, CH_G, CH_D, CH_A, CH_G, CH_A, CH_D, CH_A
};

/* How much of the arrangement sounds in each bar, 0..1: it opens quietly and builds. */
static const float ENERGY[BARS] = {
    0.55f, 0.6f, 0.65f, 0.7f, 0.8f, 0.85f, 0.85f, 0.9f,
    1.0f, 1.0f, 1.0f, 1.0f, 0.95f, 0.9f, 0.85f, 0.75f
};

/* The tune, an eighth note a slot: a note, 0 for a rest, -1 to hold the last. */
static const int8_t MELODY[BARS][SLOTS] = {
    { 81, -1, 78, -1, 74, -1, 78, -1 },
    { 76, -1, 81, -1, 85, -1, -1, -1 },
    { 83, -1, 81, -1, 78, -1, 74, -1 },
    { 79, -1, 78, -1, 76, -1, -1, -1 },
    { 78, -1, 81, -1, 86, -1, 85, -1 },
    { 83, -1, 81, -1, 85, -1, -1, -1 },
    { 83, -1, 79, -1, 74, -1, 79, -1 },
    { 81, -1, -1, -1, 76, -1, 78, 79 },
    { 78, -1, 83, -1, 86, -1, 83, -1 },
    { 79, -1, 83, -1, 86, -1, -1, -1 },
    { 85, -1, 81, -1, 78, -1, 81, -1 },
    { 76, -1, 78, -1, 81, -1, -1, -1 },
    { 83, -1, 81, -1, 79, -1, 78, -1 },
    { 76, -1, 79, -1, 85, -1, 83, -1 },
    { 86, -1, -1, -1, 81, -1, 78, -1 },
    { 76, -1, 78, -1, 81, -1, -1, -1 },
};

/* Which of a chord's four notes the broken chord plays on each eighth: a ripple up and back. */
static const uint8_t ARP[SLOTS] = { 0, 2, 1, 3, 2, 3, 1, 2 };

typedef struct Library {
    Tone glock[128];
    Tone pluck[128];
    Tone bass[128];
    Tone kick;
    Tone shaker[2];
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->glock[i].data);
        free(lib->pluck[i].data);
        free(lib->bass[i].data);
    }
    free(lib->kick.data);
    free(lib->shaker[0].data);
    free(lib->shaker[1].data);
}

static const Tone *glock(Library *lib, int midi)
{
    Tone *tone = &lib->glock[midi];
    if (tone->data == NULL) {
        /* A glockenspiel: a pure note with the bright inharmonic overtones of a struck bar, which die almost at once. */
        static const float ratio[4] = { 1.0f, 2.76f, 5.4f, 8.9f };
        static const float level[4] = { 1.0f, 0.34f, 0.14f, 0.05f };
        static const float decay[4] = { 1.0f, 0.28f, 0.14f, 0.07f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 2.0f, 4, ratio, level, decay, 0.9f);
        if (!lib->failed) {
            kit_add_click(tone, 0.06f, 0.003f, 0x6c01u + (uint32_t)midi);
        }
    }
    return tone;
}

static const Tone *pluck(Library *lib, int midi)
{
    Tone *tone = &lib->pluck[midi];
    if (tone->data == NULL) {
        /* A harp-like pluck: bright harmonics that fade fast, the fundamental ringing on. */
        static const float ratio[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
        static const float level[4] = { 1.0f, 0.5f, 0.25f, 0.1f };
        static const float decay[4] = { 1.0f, 0.5f, 0.3f, 0.2f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 1.6f, 4, ratio, level, decay, 0.7f);
    }
    return tone;
}

static const Tone *bass(Library *lib, int midi)
{
    Tone *tone = &lib->bass[midi];
    if (tone->data == NULL) {
        static const float ratio[3] = { 1.0f, 2.0f, 3.0f };
        static const float level[3] = { 1.0f, 0.3f, 0.07f };
        static const float decay[3] = { 1.0f, 0.5f, 0.25f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 1.8f, 3, ratio, level, decay, 0.6f);
    }
    return tone;
}

static void make_percussion(Library *lib)
{
    lib->failed |= !kit_drum_tone(&lib->kick, 130.0f, 58.0f, 0.045f, 0.4f, 0.11f, 0.04f);
    lib->failed |= !kit_noise_tone(&lib->shaker[0], 0.12f, 6000.0f, 12000.0f, 0.006f, 0.03f, 0xa511u);
    lib->failed |= !kit_noise_tone(&lib->shaker[1], 0.12f, 5400.0f, 11000.0f, 0.006f, 0.034f, 0xa512u);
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
            mix_pad_note(mix, start, chord->tone[k], GAIN_PAD, 0.3f, 0.9f, BAR, (int)(0.6f * RATE));
        }
        mix_place(mix, start, bass(lib, chord->bass), GAIN_BASS, 0.0f, 0.2f);
        mix_place(mix, start + 2 * BEAT, bass(lib, chord->bass), GAIN_BASS * 0.6f, 0.0f, 0.2f);
        mix_place(mix, start + 3 * BEAT + BEAT / 2, bass(lib, chord->bass + 12), GAIN_BASS * 0.3f, 0.0f, 0.2f);

        for (int slot = 0; slot < SLOTS; slot++) {
            const int note = chord->tone[ARP[slot]] + 12;
            const float pan = -0.6f + 0.17f * (float)(slot);
            mix_place(mix, slot_start(bar, slot), pluck(lib, note), GAIN_ARP * (0.4f + 0.6f * energy), pan, 0.7f);

            const int tune = MELODY[bar][slot];
            if (tune > 0) {
                mix_place(mix, slot_start(bar, slot), glock(lib, tune), GAIN_MELODY, 0.1f, 0.75f);
                /* A twinkle an eighth and a half behind: soft, on the other side. */
                mix_place(mix, slot_start(bar, slot) + 3L * BEAT / 2, glock(lib, tune + 12), GAIN_ECHO, -0.55f, 0.85f);
            }
            /* The shakers skate on the off-beats. */
            if (slot & 1) {
                mix_place(mix, slot_start(bar, slot), &lib->shaker[(slot >> 1) & 1], GAIN_SHAKER * energy, (slot & 2) ? 0.4f : -0.4f, 0.4f);
            }
        }
        mix_place(mix, start, &lib->kick, GAIN_KICK * energy, 0.0f, 0.2f);
        mix_place(mix, start + 2 * BEAT, &lib->kick, GAIN_KICK * 0.7f * energy, 0.0f, 0.2f);
    }
}

bool music_lake_render(Music *out)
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
        static const ReverbSpec room = { 1.2f, 0.86f, 0.22f, 0.018f, 0.030f, 220.0f };
        static const MasterSpec master = { 0.105f, 0.26f, 4.0f };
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
