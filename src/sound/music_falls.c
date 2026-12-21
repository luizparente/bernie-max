/*
 * music_falls.[ch] - Arctic Falls' two soundtracks (see music_falls.h).
 */
#include "sound/music_falls.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

#define RATE ((float)MUSIC_RATE)
#define BARS MUSIC_FALLS_BARS
#define BEATS 4
#define SLOTS 8                         /* eighth notes in a bar */

typedef struct Chord {
    uint8_t bass;
    uint8_t tone[4];
} Chord;

/* Cascade: A major. */
enum { CA_A, CA_E, CA_FSM, CA_D, CA_COUNT };
static const Chord CASCADE_CHORDS[CA_COUNT] = {
    [CA_A] = { 33, { 57, 61, 64, 69 } },
    [CA_E] = { 40, { 56, 59, 64, 68 } },
    [CA_FSM] = { 42, { 57, 61, 66, 69 } },
    [CA_D] = { 38, { 57, 62, 66, 69 } },
};
static const uint8_t CASCADE_PROG[BARS] = { CA_A, CA_E, CA_FSM, CA_D, CA_A, CA_E, CA_D, CA_E, CA_FSM, CA_D, CA_A, CA_E, CA_D, CA_E, CA_A, CA_E };
/* The lead: long notes, a quarter a slot pair; -1 holds, 0 rests. */
static const int8_t CASCADE_LEAD[BARS][SLOTS] = {
    { 81, -1, -1, -1, 83, -1, 85, -1 }, { 83, -1, -1, -1, 80, -1, -1, -1 }, { 81, -1, -1, -1, 78, -1, 81, -1 }, { 79, -1, 78, -1, 74, -1, -1, -1 },
    { 85, -1, -1, -1, 88, -1, 86, -1 }, { 83, -1, -1, -1, 80, -1, 83, -1 }, { 81, -1, 78, -1, 74, -1, 78, -1 }, { 80, -1, 83, -1, 80, -1, -1, -1 },
    { 78, -1, 81, -1, 85, -1, -1, -1 }, { 86, -1, 85, -1, 81, -1, 78, -1 }, { 81, -1, 85, -1, 88, -1, -1, -1 }, { 87, -1, 85, -1, 83, -1, 80, -1 },
    { 86, -1, 85, -1, 81, -1, 78, -1 }, { 80, -1, 83, -1, 87, -1, 83, -1 }, { 88, -1, -1, -1, 85, -1, 81, -1 }, { 80, -1, 83, -1, 81, -1, -1, -1 },
};

/* Rapids: F# minor, urgent. */
enum { RA_FSM, RA_D, RA_A, RA_E, RA_COUNT };
static const Chord RAPIDS_CHORDS[RA_COUNT] = {
    [RA_FSM] = { 30, { 54, 57, 61, 66 } },
    [RA_D] = { 38, { 57, 62, 66, 69 } },
    [RA_A] = { 33, { 57, 61, 64, 69 } },
    [RA_E] = { 40, { 56, 59, 64, 68 } },
};
static const uint8_t RAPIDS_PROG[BARS] = { RA_FSM, RA_FSM, RA_D, RA_E, RA_FSM, RA_FSM, RA_D, RA_E, RA_D, RA_A, RA_FSM, RA_E, RA_D, RA_A, RA_E, RA_E };
static const int8_t RAPIDS_LEAD[BARS][SLOTS] = {
    { 78, 78, -1, 81, -1, 85, 83, 81 }, { 78, -1, 81, -1, 78, -1, 76, 78 }, { 81, 81, -1, 85, -1, 90, 88, 85 }, { 80, -1, 83, -1, 88, -1, 87, 83 },
    { 78, 78, -1, 81, -1, 85, 88, 85 }, { 90, -1, 88, -1, 85, -1, 81, 85 }, { 86, 86, -1, 85, -1, 81, 78, 81 }, { 83, -1, 80, -1, 83, -1, 87, 88 },
    { 86, -1, 85, 86, -1, 90, -1, 86 }, { 85, -1, 88, -1, 85, 81, -1, 85 }, { 90, 90, -1, 88, -1, 85, 83, 81 }, { 80, 83, -1, 87, -1, 88, -1, 87 },
    { 86, 86, 85, -1, 86, 90, -1, 93 }, { 88, -1, 85, 88, -1, 93, -1, 88 }, { 87, -1, 88, 87, 83, -1, 80, 83 }, { 80, -1, 83, 87, -1, 88, 87, 83 },
};

static const uint8_t ARP[SLOTS] = { 0, 1, 2, 3, 2, 1, 2, 3 };

typedef struct Library {
    Tone lead[128];
    Tone arp[128];
    Tone bass[128];
    Tone kick;
    Tone snare;
    Tone hat;
    Tone water[2];
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->lead[i].data);
        free(lib->arp[i].data);
        free(lib->bass[i].data);
    }
    free(lib->kick.data);
    free(lib->snare.data);
    free(lib->hat.data);
    free(lib->water[0].data);
    free(lib->water[1].data);
}

/* A square-ish chip tone: the odd harmonics only. */
static const Tone *chip_tone(Library *lib, Tone *slot, int midi, float seconds, float decay, float bright)
{
    if (slot->data == NULL) {
        const float ratio[4] = { 1.0f, 3.0f, 5.0f, 7.0f };
        const float level[4] = { 1.0f, 0.33f * bright, 0.2f * bright, 0.14f * bright };
        const float tau[4] = { 1.0f, 0.8f, 0.6f, 0.5f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), seconds, 4, ratio, level, tau, decay);
    }
    return slot;
}

static void make_percussion(Library *lib, bool rapids)
{
    lib->failed |= !kit_drum_tone(&lib->kick, 140.0f, 52.0f, 0.045f, 0.34f, 0.1f, 0.05f);
    lib->failed |= !kit_noise_tone(&lib->snare, 0.2f, 1800.0f, 9000.0f, 0.002f, rapids ? 0.07f : 0.05f, 0x5a4eu);
    lib->failed |= !kit_noise_tone(&lib->hat, 0.08f, 7000.0f, 14000.0f, 0.002f, 0.018f, 0x4a7u);
    lib->failed |= !kit_noise_tone(&lib->water[0], 1.0f, 300.0f, 2400.0f, 0.25f, 0.5f, 0x3a7e1u);        /* the roar: a soft breath of noise each bar... */
    lib->failed |= !kit_noise_tone(&lib->water[1], 1.0f, 500.0f, 3600.0f, 0.2f, 0.4f, 0x3a7e2u);
}

static void arrange(Mix *mix, Library *lib, bool rapids)
{
    const int bpm = rapids ? MUSIC_FALLS_RAPIDS_BPM : MUSIC_FALLS_BPM;
    const long beat = (long)MUSIC_RATE * 60 / bpm;
    const long bar = beat * BEATS;
    const Chord *chords = rapids ? RAPIDS_CHORDS : CASCADE_CHORDS;
    const uint8_t *prog = rapids ? RAPIDS_PROG : CASCADE_PROG;
    make_percussion(lib, rapids);
    for (int b = 0; b < BARS; b++) {
        const Chord *chord = &chords[prog[b]];
        const long start = (long)b * bar;
        const float build = 0.7f + 0.3f * (float)(b % 8) / 7.0f;                             /* each half builds */
        for (int k = 0; k < 4; k++) {
            mix_pad_note(mix, start, chord->tone[k], rapids ? 0.05f : 0.075f, 0.35f, 0.9f, (int)bar, (int)(0.4f * RATE));
        }
        mix_place(mix, start, chip_tone(lib, &lib->bass[chord->bass], chord->bass, 0.5f, 0.4f, 0.5f), rapids ? 0.55f : 0.45f, 0.0f, 0.15f);
        for (int s = 0; s < SLOTS; s++) {
            const long at = start + (long)s * beat / 2;
            if (rapids || (s % 2) == 0) {
                const int note = chord->tone[ARP[s]] + 12;                                    /* the shimmering arpeggio, panned across */
                const float pan = -0.7f + 0.2f * (float)s;
                mix_place(mix, at, chip_tone(lib, &lib->arp[note], note, 0.35f, 0.5f, 1.0f), (rapids ? 0.22f : 0.2f) * build, pan, 0.8f);
            }
            if (rapids && (s % 2) == 0) {
                mix_place(mix, at, chip_tone(lib, &lib->bass[chord->bass], chord->bass, 0.5f, 0.4f, 0.5f), 0.32f, 0.0f, 0.1f);     /* the pounding bass: every beat */
            }
            const int tune = (rapids ? RAPIDS_LEAD : CASCADE_LEAD)[b][s];
            if (tune > 0) {
                mix_place(mix, at, chip_tone(lib, &lib->lead[tune], tune, rapids ? 0.5f : 1.1f, rapids ? 0.7f : 0.35f, rapids ? 1.0f : 0.6f), rapids ? 0.5f : 0.46f, 0.1f, 0.7f);
            }
            if (s % 2 == 1) {
                mix_place(mix, at, &lib->hat, rapids ? 0.14f : 0.09f, (s & 2) ? 0.4f : -0.4f, 0.3f);
            }
        }
        for (int bt = 0; bt < BEATS; bt++) {
            const long at = start + (long)bt * beat;
            if (rapids || bt % 2 == 0) {
                mix_place(mix, at, &lib->kick, rapids ? 0.4f : 0.34f, 0.0f, 0.15f);          /* the steady drum */
            }
            if (bt % 2 == 1) {
                mix_place(mix, at, &lib->snare, rapids ? 0.34f : 0.2f, 0.0f, 0.4f);
            }
        }
        mix_place(mix, start, &lib->water[b % 2], rapids ? 0.3f : 0.2f, b % 2 ? 0.3f : -0.3f, 0.5f);        /* the roar of the water */
        mix_place(mix, start + bar / 2, &lib->water[(b + 1) % 2], rapids ? 0.24f : 0.15f, b % 2 ? -0.3f : 0.3f, 0.5f);
    }
}

static bool render(Music *out, bool rapids)
{
    const int frames = rapids ? MUSIC_FALLS_RAPIDS_FRAMES : MUSIC_FALLS_FRAMES;
    out->data = NULL;
    out->frames = 0;
    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)frames * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, frames);
    if (ok) {
        arrange(&mix, lib, rapids);
        ok = !lib->failed;
    }
    if (ok) {
        static const ReverbSpec room = { 1.4f, 0.88f, 0.24f, 0.020f, 0.034f, 240.0f };
        static const MasterSpec master = { 0.105f, 0.26f, 4.0f };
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
    out->frames = frames;
    return true;
}

bool music_falls_render(Music *out)
{
    return render(out, false);
}

bool music_falls_rapids_render(Music *out)
{
    return render(out, true);
}
