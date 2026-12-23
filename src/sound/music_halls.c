/*
 * music_halls.[ch] - The Snow Queen's Halls' two soundtracks (see music_halls.h).
 */
#include "sound/music_halls.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

#define RATE ((float)MUSIC_RATE)
#define BARS MUSIC_HALLS_BARS
#define BEATS MUSIC_HALLS_BEATS_PER_BAR
#define SLOTS 6                         /* eighth notes in a bar of three */

typedef struct Chord {
    uint8_t bass;
    uint8_t tone[3];
} Chord;

enum { C_GM, C_CM, C_D, C_EB, C_BB, C_F, C_A, C_COUNT };

static const Chord CHORDS[C_COUNT] = {
    [C_GM] = { 43, { 55, 58, 62 } },
    [C_CM] = { 36, { 55, 60, 63 } },
    [C_D] = { 38, { 54, 57, 62 } },
    [C_EB] = { 39, { 55, 58, 63 } },
    [C_BB] = { 34, { 53, 58, 62 } },
    [C_F] = { 41, { 53, 57, 60 } },
    [C_A] = { 33, { 52, 57, 61 } },
};

static const uint8_t PROG[BARS] = {
    C_GM, C_GM, C_CM, C_CM, C_D, C_D, C_GM, C_GM, C_EB, C_EB, C_BB, C_BB, C_CM, C_CM, C_D, C_D,
    C_GM, C_F, C_EB, C_D, C_CM, C_GM, C_A, C_D, C_BB, C_F, C_GM, C_EB, C_CM, C_D, C_GM, C_GM,
};

/* The tune: -1 lets the note before ring on, 0 rests. */
static const int8_t LEAD[BARS][SLOTS] = {
    { 74, -1, -1, -1, 70, -1 }, { 67, -1, 69, -1, 70, -1 }, { 75, -1, -1, -1, 72, -1 }, { 67, -1, -1, -1, -1, -1 },
    { 78, -1, -1, -1, 74, -1 }, { 69, -1, 70, -1, 72, -1 }, { 70, -1, -1, -1, -1, -1 }, { 67, 70, 74, 79, 74, 70 },
    { 79, -1, -1, 77, 75, -1 }, { 70, -1, 75, -1, 79, -1 }, { 77, -1, -1, -1, 74, -1 }, { 70, -1, -1, -1, -1, -1 },
    { 75, -1, 74, -1, 72, -1 }, { 79, -1, -1, -1, 75, -1 }, { 74, -1, 73, -1, 74, -1 }, { 66, 69, 72, 74, 78, 81 },
    { 82, -1, -1, -1, 81, -1 }, { 81, -1, 79, -1, 77, -1 }, { 79, -1, -1, -1, 77, -1 }, { 78, -1, -1, -1, -1, -1 },
    { 75, -1, 79, -1, 84, -1 }, { 82, -1, -1, -1, 74, -1 }, { 73, -1, 76, -1, 81, -1 }, { 81, -1, 78, -1, 74, -1 },
    { 77, -1, -1, -1, -1, 74 }, { 72, -1, -1, -1, 77, -1 }, { 74, -1, -1, -1, 79, -1 }, { 75, -1, -1, -1, 70, -1 },
    { 72, -1, 75, -1, 79, -1 }, { 78, -1, 81, -1, 84, -1 }, { 82, -1, -1, -1, 79, -1 }, { 79, 74, 70, 74, 72, 69 },
};

typedef struct Library {
    Tone pluck[128];
    Tone bell[128];
    Tone bass[128];
    Tone timpani;
    Tone brush;
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->pluck[i].data);
        free(lib->bell[i].data);
        free(lib->bass[i].data);
    }
    free(lib->timpani.data);
    free(lib->brush.data);
}

/* A plucked quill: many partials, the high ones gone first, and the little tick of the jack. */
static const Tone *harpsichord(Library *lib, int midi)
{
    Tone *slot = &lib->pluck[midi];
    if (slot->data == NULL) {
        static const float ratio[8] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f };
        static const float level[8] = { 0.8f, 1.0f, 0.7f, 0.55f, 0.45f, 0.3f, 0.24f, 0.18f };
        static const float tau[8] = { 1.0f, 0.8f, 0.66f, 0.55f, 0.45f, 0.36f, 0.3f, 0.25f };
        if (kit_additive_tone(slot, dsp_midi_hz((float)midi), 0.9f, 8, ratio, level, tau, 0.42f)) {
            kit_add_click(slot, 0.35f, 0.004f, 0x9a11u + (uint32_t)midi);
        } else {
            lib->failed = true;
        }
    }
    return slot;
}

/* A struck bar of glass: the partials of a small bell, not in tune with each other. */
static const Tone *glass_bell(Library *lib, int midi)
{
    Tone *slot = &lib->bell[midi];
    if (slot->data == NULL) {
        static const float ratio[4] = { 1.0f, 2.76f, 5.4f, 8.93f };
        static const float level[4] = { 1.0f, 0.42f, 0.18f, 0.07f };
        static const float tau[4] = { 1.0f, 0.55f, 0.32f, 0.2f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), 1.8f, 4, ratio, level, tau, 0.75f);
    }
    return slot;
}

static const Tone *low_string(Library *lib, int midi)
{
    Tone *slot = &lib->bass[midi];
    if (slot->data == NULL) {
        static const float ratio[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
        static const float level[4] = { 1.0f, 0.5f, 0.2f, 0.08f };
        static const float tau[4] = { 1.0f, 0.7f, 0.5f, 0.35f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), 1.4f, 4, ratio, level, tau, 0.8f);
    }
    return slot;
}

static void arrange(Mix *mix, Library *lib, bool throne)
{
    const long beat = (long)MUSIC_RATE * 60 / (throne ? MUSIC_THRONE_BPM : MUSIC_HALLS_BPM);
    const long bar = beat * BEATS;
    lib->failed |= !kit_drum_tone(&lib->timpani, 118.0f, 73.4f, 0.03f, 0.9f, 0.3f, 0.12f);
    lib->failed |= !kit_noise_tone(&lib->brush, 0.3f, 3000.0f, 9000.0f, 0.02f, 0.06f, 0x6a55u);
    for (int b = 0; b < BARS; b++) {
        const Chord *chord = &CHORDS[PROG[b]];
        const long start = (long)b * bar;
        for (int k = 0; k < 3; k++) {
            mix_pad_note(mix, start, chord->tone[k], throne ? 0.075f : 0.062f, throne ? 0.22f : 0.3f, 0.9f, (int)bar, (int)(0.3f * RATE));
        }
        mix_place(mix, start, low_string(lib, chord->bass), throne ? 0.5f : 0.46f, 0.0f, 0.3f);          /* the slow bass: the downbeat... */
        mix_place(mix, start + 2 * beat, low_string(lib, chord->bass + 7), 0.14f, 0.0f, 0.3f);           /* ...and a soft fifth to lead the next */
        for (int bt = 1; bt < BEATS; bt++) {                                                              /* pah, pah */
            for (int k = 0; k < 3; k++) {
                mix_place(mix, start + (long)bt * beat + k * 140, harpsichord(lib, chord->tone[k] + 12), 0.09f, -0.45f + 0.1f * (float)k, 0.5f);
            }
            mix_place(mix, start + (long)bt * beat, &lib->brush, throne ? 0.1f : 0.05f, 0.35f, 0.4f);
        }
        for (int s = 0; s < SLOTS; s++) {
            const long at = start + (long)s * beat / 2;
            const int tune = LEAD[b][s];
            if (tune > 0) {
                mix_place(mix, at, harpsichord(lib, tune), 0.5f, 0.12f, 0.55f);
                if (throne) {
                    mix_place(mix, at, harpsichord(lib, tune - 12), 0.3f, -0.12f, 0.5f);
                }
            }
        }
        if (b % 2 == 0) {                                                                                 /* the glass answers */
            mix_place(mix, start, glass_bell(lib, chord->tone[2] + 24), throne ? 0.1f : 0.14f, b % 4 ? 0.6f : -0.6f, 0.9f);
        }
        if (b % 8 == 7) {                                                                                 /* a run of glass up to the next phrase */
            for (int k = 0; k < 3; k++) {
                mix_place(mix, start + (long)(k + 3) * beat / 2, glass_bell(lib, chord->tone[k] + 24), 0.11f, -0.5f + 0.5f * (float)k, 0.9f);
            }
        }
        if (!throne) {
            continue;
        }
        mix_pad_note(mix, start, chord->bass + 12, 0.11f, 0.12f, 0.7f, (int)bar, (int)(0.2f * RATE));     /* the low pedal */
        for (int s = 0; s < SLOTS * 2; s++) {                                                             /* the shivering strings */
            const long at = start + (long)s * beat / 4;
            mix_pad_note(mix, at, chord->tone[s % 2 ? 2 : 1] + 24, 0.024f, 0.7f, 0.8f, (int)(beat / 4), (int)(0.025f * RATE));
        }
        mix_place(mix, start, &lib->timpani, 0.5f, -0.1f, 0.5f);
        if (b % 4 == 3) {
            mix_place(mix, start + 2 * beat, &lib->timpani, 0.3f, 0.1f, 0.5f);
        }
        if (b % 8 == 7) {                                                                                 /* the roll into the next phrase */
            for (int s = 0; s < 6; s++) {
                mix_place(mix, start + 2 * beat + (long)s * beat / 6, &lib->timpani, 0.14f + 0.05f * (float)s, 0.0f, 0.4f);
            }
        }
        if (b % 4 == 0) {
            mix_place(mix, start, glass_bell(lib, chord->bass + 24), 0.2f, 0.0f, 1.0f);                   /* a bell tolls low */
        }
    }
}

static bool render(Music *out, bool throne)
{
    const int frames = throne ? MUSIC_THRONE_FRAMES : MUSIC_HALLS_FRAMES;
    out->data = NULL;
    out->frames = 0;
    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)frames * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, frames);
    if (ok) {
        arrange(&mix, lib, throne);
        ok = !lib->failed;
    }
    if (ok) {
        static const ReverbSpec ballroom = { 1.35f, 0.88f, 0.3f, 0.022f, 0.032f, 220.0f };
        static const ReverbSpec throne_room = { 1.5f, 0.9f, 0.36f, 0.030f, 0.032f, 180.0f };
        static const MasterSpec master = { 0.1f, 0.26f, 3.5f };
        static const MasterSpec heavy = { 0.11f, 0.24f, 2.0f };
        mix_remove_dc(&mix);
        mix_reverb(&mix, throne ? &throne_room : &ballroom, throne ? 0.85f : 0.75f);
        mix_master(&mix, throne ? &heavy : &master, data);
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

bool music_halls_render(Music *out)
{
    return render(out, false);
}

bool music_throne_render(Music *out)
{
    return render(out, true);
}
