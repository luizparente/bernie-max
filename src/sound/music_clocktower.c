/*
 * music_clocktower.[ch] - The Clocktower's two soundtracks (see music_clocktower.h).
 */
#include "sound/music_clocktower.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

#define RATE  ((float)MUSIC_RATE)
#define BARS  MUSIC_CLOCKTOWER_BARS
#define BEATS MUSIC_CLOCKTOWER_BEATS_PER_BAR
#define SLOTS 6                         /* eighth notes in a bar of three */

typedef struct Chord {
    uint8_t bass;
    uint8_t fifth;                      /* the bass's other note, on the odd bars */
    uint8_t tone[3];
} Chord;

enum { CH_EM, CH_AM, CH_B7, CH_C, CH_G, CH_COUNT };
static const Chord CHORDS[CH_COUNT] = {
    [CH_EM] = { 40, 47, { 55, 59, 64 } },
    [CH_AM] = { 45, 40, { 57, 60, 64 } },
    [CH_B7] = { 35, 42, { 57, 59, 63 } },
    [CH_C] = { 36, 43, { 55, 60, 64 } },
    [CH_G] = { 43, 38, { 55, 59, 62 } },
};
static const uint8_t PROG[BARS] = { CH_EM, CH_EM, CH_AM, CH_AM, CH_B7, CH_B7, CH_EM, CH_EM, CH_C, CH_G, CH_AM, CH_EM, CH_C, CH_G, CH_B7, CH_B7,
                                    CH_AM, CH_EM, CH_B7, CH_EM, CH_C, CH_AM, CH_B7, CH_EM };
/* The music box's tune, an eighth a slot; -1 lets the last note ring, 0 rests. */
static const int8_t LEAD[BARS][SLOTS] = {
    { 76, -1, 79, -1, 83, -1 }, { 88, -1, -1, -1, 86, 83 }, { 84, -1, 83, -1, 81, -1 }, { 76, -1, -1, -1, 81, -1 },
    { 78, -1, 81, -1, 87, -1 }, { 83, -1, 81, 78, 75, -1 }, { 76, -1, 79, -1, 83, 81 }, { 79, -1, 76, -1, -1, -1 },
    { 79, -1, 84, -1, 88, -1 }, { 86, -1, -1, -1, 83, -1 }, { 84, -1, 88, -1, 81, 84 }, { 83, -1, 79, -1, -1, -1 },
    { 84, -1, 88, -1, 91, -1 }, { 86, -1, 83, -1, 79, 83 }, { 81, -1, 87, -1, 90, -1 }, { 87, -1, 83, -1, 78, -1 },
    { 88, 86, 84, -1, 81, -1 }, { 83, 81, 79, -1, 76, -1 }, { 78, 79, 81, -1, 87, -1 }, { 88, -1, -1, -1, 83, -1 },
    { 84, 83, 84, -1, 88, -1 }, { 81, -1, 84, -1, 81, -1 }, { 83, -1, 81, -1, 78, 75 }, { 76, -1, -1, -1, 71, 75 },
};

typedef struct Library {
    Tone box[128];
    Tone pluck[128];
    Tone bass[128];
    Tone toll;
    Tone kick;
    Tone tick;
    Tone tock;
    Tone clunk;
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->box[i].data);
        free(lib->pluck[i].data);
        free(lib->bass[i].data);
    }
    free(lib->toll.data);
    free(lib->kick.data);
    free(lib->tick.data);
    free(lib->tock.data);
    free(lib->clunk.data);
}

/* A music box's tooth: the note, a high partial that is not in tune with it and the tick of the pin. */
static const Tone *box_tone(Library *lib, int midi)
{
    Tone *slot = &lib->box[midi];
    if (slot->data == NULL) {
        const float ratio[4] = { 1.0f, 2.0f, 3.98f, 6.8f };
        const float level[4] = { 1.0f, 0.18f, 0.3f, 0.1f };
        const float tau[4] = { 1.0f, 0.6f, 0.3f, 0.12f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), 1.2f, 4, ratio, level, tau, 0.5f);
        if (slot->data != NULL) {
            kit_add_click(slot, 0.12f, 0.004f, 0x71c4u + (uint32_t)midi);
        }
    }
    return slot;
}

/* The waltz's "pah": a short plucked string. */
static const Tone *pluck_tone(Library *lib, int midi)
{
    Tone *slot = &lib->pluck[midi];
    if (slot->data == NULL) {
        const float ratio[3] = { 1.0f, 2.0f, 3.0f };
        const float level[3] = { 1.0f, 0.4f, 0.15f };
        const float tau[3] = { 1.0f, 0.6f, 0.4f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), 0.45f, 3, ratio, level, tau, 0.13f);
    }
    return slot;
}

static const Tone *bass_tone(Library *lib, int midi)
{
    Tone *slot = &lib->bass[midi];
    if (slot->data == NULL) {
        const float ratio[3] = { 1.0f, 2.0f, 3.0f };
        const float level[3] = { 1.0f, 0.35f, 0.12f };
        const float tau[3] = { 1.0f, 0.5f, 0.3f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), 0.8f, 3, ratio, level, tau, 0.3f);
    }
    return slot;
}

static void make_works(Library *lib)
{
    const float ratio[4] = { 1.0f, 2.0f, 2.76f, 5.4f };
    const float level[4] = { 1.0f, 0.5f, 0.45f, 0.18f };
    const float tau[4] = { 1.0f, 0.7f, 0.45f, 0.2f };
    lib->failed |= !kit_additive_tone(&lib->toll, 164.8f, 2.4f, 4, ratio, level, tau, 1.1f);      /* the great bell, an E */
    lib->failed |= !kit_drum_tone(&lib->kick, 120.0f, 48.0f, 0.04f, 0.3f, 0.09f, 0.04f);
    lib->failed |= !kit_noise_tone(&lib->tick, 0.05f, 3200.0f, 9000.0f, 0.001f, 0.008f, 0x71c1u);
    lib->failed |= !kit_noise_tone(&lib->tock, 0.07f, 1100.0f, 3000.0f, 0.001f, 0.014f, 0x70c2u);
    lib->failed |= !kit_noise_tone(&lib->clunk, 0.2f, 180.0f, 1400.0f, 0.003f, 0.04f, 0xc1c3u);
}

static void arrange(Mix *mix, Library *lib, bool racing)
{
    const int bpm = racing ? MUSIC_CLOCKTOWER_BELL_BPM : MUSIC_CLOCKTOWER_BPM;
    const long beat = (long)MUSIC_RATE * 60 / bpm;
    const long bar = beat * BEATS;
    make_works(lib);
    for (int b = 0; b < BARS; b++) {
        const Chord *chord = &CHORDS[PROG[b]];
        const long start = (long)b * bar;
        for (int k = 0; k < 3; k++) {
            mix_pad_note(mix, start, chord->tone[k], racing ? 0.045f : 0.055f, 0.3f, 0.9f, (int)bar, (int)(0.2f * RATE));
        }
        mix_place(mix, start, bass_tone(lib, b % 2 ? chord->fifth : chord->bass), 0.5f, 0.0f, 0.2f);          /* oom... */
        for (int bt = 1; bt < BEATS; bt++) {                                                                  /* ...pah, pah */
            for (int k = 0; k < 3; k++) {
                mix_place(mix, start + (long)bt * beat, pluck_tone(lib, chord->tone[k]), 0.13f, -0.4f + 0.4f * (float)k, 0.45f);
            }
            if (racing) {
                mix_place(mix, start + (long)bt * beat, bass_tone(lib, chord->bass), 0.26f, 0.0f, 0.1f);
            }
        }
        for (int s = 0; s < SLOTS; s++) {
            const long at = start + (long)s * beat / 2;
            const int tune = LEAD[b][s];
            if (tune > 0) {
                mix_place(mix, at, box_tone(lib, tune), 0.4f, 0.15f, 0.65f);
                if (racing) {
                    mix_place(mix, at, box_tone(lib, tune + 12), 0.14f, -0.25f, 0.7f);
                }
            }
            if (s % 2 == 0) {                                                                                 /* tick, tock, on the beats */
                mix_place(mix, at, (s / 2) % 2 == 0 ? &lib->tick : &lib->tock, 0.2f, (s / 2) % 2 ? 0.45f : -0.45f, 0.25f);
            } else if (racing) {
                mix_place(mix, at, &lib->tick, 0.13f, s % 4 == 1 ? 0.3f : -0.3f, 0.25f);                       /* the works racing: every eighth */
            }
        }
        if (b % 2 == 1) {
            mix_place(mix, start + 5 * beat / 2, &lib->clunk, 0.22f, b % 4 == 1 ? -0.6f : 0.6f, 0.5f);        /* a great wheel engaging */
        }
        if (racing) {
            mix_place(mix, start, &lib->kick, 0.36f, 0.0f, 0.15f);
            if (b % 8 == 0) {
                mix_place(mix, start, &lib->toll, 0.3f, 0.0f, 0.8f);
            }
        }
    }
}

static bool render(Music *out, bool racing)
{
    const int frames = racing ? MUSIC_CLOCKTOWER_BELL_FRAMES : MUSIC_CLOCKTOWER_FRAMES;
    out->data = NULL;
    out->frames = 0;
    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)frames * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, frames);
    if (ok) {
        arrange(&mix, lib, racing);
        ok = !lib->failed;
    }
    if (ok) {
        static const ReverbSpec room = { 1.5f, 0.87f, 0.3f, 0.026f, 0.034f, 240.0f };       /* a tall stone shaft */
        static const MasterSpec master = { 0.1f, 0.26f, 3.0f };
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
    out->frames = frames;
    return true;
}

bool music_clocktower_render(Music *out)
{
    return render(out, false);
}

bool music_clocktower_bell_render(Music *out)
{
    return render(out, true);
}
