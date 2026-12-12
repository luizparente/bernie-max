/*
 * music_workshop.[ch] - "Clockwork Carol" (see music_workshop.h).
 */
#include "sound/music_workshop.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_WORKSHOP_FRAMES,
    BEAT = MUSIC_WORKSHOP_SAMPLES_PER_BEAT,
    BAR = MUSIC_WORKSHOP_SAMPLES_PER_BEAT * MUSIC_WORKSHOP_BEATS_PER_BAR,
    BARS = MUSIC_WORKSHOP_BARS,
    SLOTS = 8                       /* eighth notes in a bar */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_PAD        0.060f
#define GAIN_BASS       0.50f
#define GAIN_ARP        0.20f
#define GAIN_MELODY     0.72f
#define GAIN_KICK       0.30f
#define GAIN_TICK       0.16f
#define GAIN_HAT        0.07f

typedef struct Chord {
    uint8_t bass;
    uint8_t tone[4];
} Chord;

enum {
    CH_C, CH_AM, CH_F, CH_G, CH_EM, CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_C] = { 36, { 55, 60, 64, 67 } },        /* C */
    [CH_AM] = { 45, { 57, 60, 64, 69 } },       /* A minor */
    [CH_F] = { 41, { 53, 57, 60, 65 } },        /* F */
    [CH_G] = { 43, { 55, 59, 62, 67 } },        /* G */
    [CH_EM] = { 40, { 55, 59, 64, 67 } },       /* E minor */
};

static const uint8_t PROGRESSION[BARS] = {
    CH_C, CH_AM, CH_F, CH_G, CH_C, CH_EM, CH_F, CH_G,
    CH_AM, CH_F, CH_C, CH_G, CH_F, CH_G, CH_C, CH_C
};

/* How much of the arrangement sounds in each bar, 0..1: it opens lightly and builds. */
static const float ENERGY[BARS] = {
    0.60f, 0.65f, 0.70f, 0.75f, 0.80f, 0.85f, 0.85f, 0.90f,
    1.00f, 1.00f, 1.00f, 1.00f, 0.95f, 0.90f, 0.85f, 0.75f
};

/* The tune, an eighth note a slot: a note, 0 for a rest, -1 to hold the last. All C major (C D E F G A B). */
static const int8_t MELODY[BARS][SLOTS] = {
    { 79, -1, 76, -1, 72, -1, 76, -1 },
    { 81, -1, 76, -1, 72, -1, -1, -1 },
    { 77, -1, 81, -1, 84, -1, 81, -1 },
    { 83, -1, 79, -1, 74, -1, -1, -1 },
    { 84, -1, 79, -1, 76, -1, 79, -1 },
    { 83, -1, 79, -1, 76, -1, -1, -1 },
    { 81, -1, 84, -1, 88, -1, 84, -1 },
    { 86, -1, 83, -1, 79, -1, 83, -1 },
    { 81, -1, 84, -1, 88, -1, 84, -1 },
    { 84, -1, 81, -1, 77, -1, 81, -1 },
    { 79, -1, 84, -1, 79, -1, 76, -1 },
    { 74, -1, 79, -1, 83, -1, -1, -1 },
    { 77, -1, 81, -1, 84, -1, 81, -1 },
    { 83, -1, 86, -1, 83, -1, 79, -1 },
    { 84, -1, -1, -1, 79, -1, 76, -1 },
    { 72, -1, 76, -1, 79, -1, -1, -1 },
};

/* Which of a chord's four notes the broken chord ticks on each eighth. */
static const uint8_t ARP[SLOTS] = { 0, 2, 1, 3, 0, 2, 1, 3 };

typedef struct Library {
    Tone box[128];
    Tone arp[128];
    Tone bass[128];
    Tone kick;
    Tone tick[2];
    Tone hat[2];
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->box[i].data);
        free(lib->arp[i].data);
        free(lib->bass[i].data);
    }
    free(lib->kick.data);
    free(lib->tick[0].data);
    free(lib->tick[1].data);
    free(lib->hat[0].data);
    free(lib->hat[1].data);
}

/* The music box: a steel comb plucked by a pin; a pure note with a thin overtone that dies at once. */
static const Tone *box(Library *lib, int midi)
{
    Tone *tone = &lib->box[midi];
    if (tone->data == NULL) {
        static const float ratio[3] = { 1.0f, 3.0f, 6.1f };
        static const float level[3] = { 1.0f, 0.3f, 0.1f };
        static const float decay[3] = { 1.0f, 0.22f, 0.1f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 1.6f, 3, ratio, level, decay, 0.7f);
        if (!lib->failed) {
            kit_add_click(tone, 0.05f, 0.002f, 0x7c01u + (uint32_t)midi);
        }
    }
    return tone;
}

/* The ticking broken chord: a bright square-ish pluck, short. */
static const Tone *arp(Library *lib, int midi)
{
    Tone *tone = &lib->arp[midi];
    if (tone->data == NULL) {
        static const float ratio[3] = { 1.0f, 3.0f, 5.0f };
        static const float level[3] = { 1.0f, 0.33f, 0.2f };
        static const float decay[3] = { 1.0f, 0.5f, 0.3f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 0.5f, 3, ratio, level, decay, 0.18f);
    }
    return tone;
}

/* The pizzicato bass: a square wave that bounces. */
static const Tone *bass(Library *lib, int midi)
{
    Tone *tone = &lib->bass[midi];
    if (tone->data == NULL) {
        static const float ratio[3] = { 1.0f, 3.0f, 5.0f };
        static const float level[3] = { 1.0f, 0.33f, 0.2f };
        static const float decay[3] = { 1.0f, 0.5f, 0.3f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 0.7f, 3, ratio, level, decay, 0.22f);
    }
    return tone;
}

static void make_percussion(Library *lib)
{
    lib->failed |= !kit_drum_tone(&lib->kick, 130.0f, 58.0f, 0.045f, 0.4f, 0.1f, 0.04f);
    lib->failed |= !kit_noise_tone(&lib->tick[0], 0.09f, 2600.0f, 4600.0f, 0.001f, 0.014f, 0x7c11u);       /* the tick... */
    lib->failed |= !kit_noise_tone(&lib->tick[1], 0.09f, 1700.0f, 3100.0f, 0.001f, 0.016f, 0x7c12u);       /* ...and the lower tock */
    lib->failed |= !kit_noise_tone(&lib->hat[0], 0.06f, 7000.0f, 13000.0f, 0.0f, 0.01f, 0x7c13u);
    lib->failed |= !kit_noise_tone(&lib->hat[1], 0.06f, 6200.0f, 12500.0f, 0.0f, 0.012f, 0x7c14u);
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
            mix_pad_note(mix, start, chord->tone[k], GAIN_PAD, 0.25f, 0.8f, BAR, (int)(0.6f * RATE));
        }
        mix_place(mix, start, bass(lib, chord->bass), GAIN_BASS, 0.0f, 0.15f);
        mix_place(mix, start + BEAT, bass(lib, chord->bass + 12), GAIN_BASS * 0.45f, 0.0f, 0.15f);
        mix_place(mix, start + 2 * BEAT, bass(lib, chord->bass), GAIN_BASS * 0.8f, 0.0f, 0.15f);
        mix_place(mix, start + 3 * BEAT, bass(lib, chord->bass + 7), GAIN_BASS * 0.45f, 0.0f, 0.15f);
        for (int beat = 0; beat < 4; beat++) {                  /* the clock: tick, tock, tick, tock */
            mix_place(mix, start + (long)beat * BEAT, &lib->tick[beat & 1], GAIN_TICK, (beat & 1) ? 0.3f : -0.3f, 0.3f);
        }
        mix_place(mix, start, &lib->kick, GAIN_KICK * energy, 0.0f, 0.15f);
        mix_place(mix, start + 2 * BEAT, &lib->kick, GAIN_KICK * 0.8f * energy, 0.0f, 0.15f);

        for (int slot = 0; slot < SLOTS; slot++) {
            const int note = chord->tone[ARP[slot]] + 12;
            mix_place(mix, slot_start(bar, slot), arp(lib, note), GAIN_ARP * (0.35f + 0.65f * energy), -0.5f + 0.14f * (float)slot, 0.5f);
            const int tune = MELODY[bar][slot];
            if (tune > 0) {
                mix_place(mix, slot_start(bar, slot), box(lib, tune), GAIN_MELODY, 0.12f, 0.7f);
            }
            if (slot & 1) {                                     /* sixteenth hats between the ticks */
                mix_place(mix, slot_start(bar, slot) - BEAT / 4, &lib->hat[(slot >> 1) & 1], GAIN_HAT * energy, 0.45f, 0.3f);
                mix_place(mix, slot_start(bar, slot), &lib->hat[(slot >> 1) & 1], GAIN_HAT * energy, -0.45f, 0.3f);
            }
        }
    }
}

bool music_workshop_render(Music *out)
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
        static const ReverbSpec room = { 1.0f, 0.84f, 0.2f, 0.016f, 0.028f, 240.0f };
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
