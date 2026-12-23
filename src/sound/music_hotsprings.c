/*
 * music_hotsprings.[ch] - The Hot Springs' two soundtracks (see music_hotsprings.h).
 */
#include "sound/music_hotsprings.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

#define RATE ((float)MUSIC_RATE)
#define BARS MUSIC_HOTSPRINGS_BARS
#define BEATS MUSIC_HOTSPRINGS_BEATS_PER_BAR
#define SLOTS 8                         /* eighth notes in a bar */

typedef struct Chord {
    uint8_t bass;
    uint8_t tone[3];
} Chord;

/* Lantern Bath: G major. */
enum { LA_G, LA_EM, LA_C, LA_D };
static const Chord BATH_CHORDS[4] = {
    [LA_G] = { 43, { 55, 59, 62 } },
    [LA_EM] = { 40, { 55, 59, 64 } },
    [LA_C] = { 36, { 55, 60, 64 } },
    [LA_D] = { 38, { 57, 62, 66 } },
};
static const uint8_t BATH_PROG[BARS] = { LA_G, LA_EM, LA_C, LA_D, LA_G, LA_EM, LA_C, LA_D, LA_C, LA_G, LA_C, LA_D, LA_EM, LA_C, LA_D, LA_G };
/* The marimba's tune (0 rests): pentatonic, with room to breathe. */
static const uint8_t BATH_LEAD[BARS][SLOTS] = {
    { 74, 0, 79, 0, 81, 79, 0, 74 }, { 76, 0, 0, 71, 74, 0, 76, 0 }, { 79, 0, 76, 79, 81, 0, 84, 0 }, { 81, 0, 79, 0, 74, 0, 0, 0 },
    { 74, 0, 79, 0, 81, 83, 0, 86 }, { 83, 0, 0, 79, 76, 0, 79, 0 }, { 84, 0, 83, 81, 79, 0, 76, 0 }, { 74, 0, 76, 0, 81, 0, 0, 0 },
    { 88, 0, 86, 0, 84, 0, 79, 0 }, { 86, 0, 83, 0, 79, 0, 74, 0 }, { 76, 79, 0, 84, 0, 81, 79, 0 }, { 81, 0, 0, 78, 81, 0, 86, 0 },
    { 83, 0, 79, 83, 0, 88, 86, 0 }, { 84, 0, 79, 0, 76, 0, 79, 81 }, { 74, 0, 78, 0, 81, 0, 86, 84 }, { 79, 0, 0, 0, 74, 0, 0, 0 },
};

/* Rolling Boil: E minor. */
enum { BO_EM, BO_C, BO_D, BO_BM };
static const Chord BOIL_CHORDS[4] = {
    [BO_EM] = { 40, { 55, 59, 64 } },
    [BO_C] = { 36, { 55, 60, 64 } },
    [BO_D] = { 38, { 57, 62, 66 } },
    [BO_BM] = { 35, { 54, 59, 62 } },
};
static const uint8_t BOIL_PROG[BARS] = { BO_EM, BO_EM, BO_C, BO_D, BO_EM, BO_EM, BO_C, BO_BM, BO_C, BO_D, BO_EM, BO_EM, BO_C, BO_D, BO_BM, BO_BM };
static const uint8_t BOIL_LEAD[BARS][SLOTS] = {
    { 76, 76, 0, 79, 0, 83, 81, 79 }, { 76, 0, 79, 0, 76, 74, 71, 74 }, { 79, 79, 0, 84, 0, 88, 86, 84 }, { 81, 0, 86, 0, 90, 88, 86, 81 },
    { 76, 76, 0, 79, 0, 83, 86, 83 }, { 88, 0, 86, 83, 0, 79, 81, 83 }, { 84, 84, 0, 83, 0, 79, 76, 79 }, { 78, 0, 74, 0, 78, 81, 83, 86 },
    { 88, 0, 84, 88, 0, 91, 88, 84 }, { 86, 0, 90, 0, 93, 90, 86, 0 }, { 88, 88, 0, 86, 0, 83, 81, 79 }, { 76, 79, 83, 88, 0, 83, 79, 76 },
    { 84, 84, 83, 0, 84, 88, 0, 91 }, { 90, 0, 86, 90, 0, 93, 0, 90 }, { 83, 0, 86, 83, 78, 0, 74, 78 }, { 83, 0, 86, 0, 90, 86, 83, 78 },
};

static const uint8_t RIPPLE[SLOTS] = { 0, 1, 2, 1, 0, 2, 1, 2 };

typedef struct Library {
    Tone marimba[128];
    Tone soft[128];
    Tone bass[128];
    Tone kick;
    Tone block;
    Tone shaker;
    Tone bubble[3];
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->marimba[i].data);
        free(lib->soft[i].data);
        free(lib->bass[i].data);
    }
    free(lib->kick.data);
    free(lib->block.data);
    free(lib->shaker.data);
    for (int i = 0; i < 3; i++) {
        free(lib->bubble[i].data);
    }
}

/* A struck bar of wood over its tube: the fundamental rings, the fourth harmonic and the ninth knock and are gone. */
static const Tone *marimba(Library *lib, Tone *slot, int midi, float tau, float knock)
{
    if (slot->data == NULL) {
        const float ratio[3] = { 1.0f, 3.93f, 9.2f };
        const float level[3] = { 1.0f, 0.28f * knock, 0.1f * knock };
        const float decay[3] = { 1.0f, 0.22f, 0.1f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), tau * 3.0f, 3, ratio, level, decay, tau);
        if (!lib->failed) {
            kit_add_click(slot, 0.05f * knock, 0.003f, 0x6a21u + (uint32_t)midi);
        }
    }
    return slot;
}

static const Tone *round_bass(Library *lib, int midi)
{
    Tone *slot = &lib->bass[midi];
    if (slot->data == NULL) {
        const float ratio[3] = { 1.0f, 2.0f, 3.0f };
        const float level[3] = { 1.0f, 0.3f, 0.08f };
        const float decay[3] = { 1.0f, 0.5f, 0.3f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), 0.9f, 3, ratio, level, decay, 0.3f);
    }
    return slot;
}

static void make_percussion(Library *lib, bool boil)
{
    lib->failed |= !kit_drum_tone(&lib->kick, 120.0f, 50.0f, 0.04f, 0.3f, 0.09f, 0.04f);
    lib->failed |= !kit_drum_tone(&lib->block, boil ? 1250.0f : 980.0f, boil ? 880.0f : 720.0f, 0.008f, 0.1f, 0.022f, 0.14f);
    lib->failed |= !kit_noise_tone(&lib->shaker, 0.09f, 5200.0f, 12000.0f, 0.012f, 0.022f, 0x71a3u);
    for (int i = 0; i < 3; i++) {                                                        /* bubbles: a sine whose pitch leaps UP as it dies */
        lib->failed |= !kit_drum_tone(&lib->bubble[i], 260.0f + 120.0f * (float)i, 780.0f + 260.0f * (float)i, 0.03f, 0.12f, 0.035f, 0.0f);
    }
}

static void arrange(Mix *mix, Library *lib, bool boil)
{
    const int bpm = boil ? MUSIC_HOTSPRINGS_BOIL_BPM : MUSIC_HOTSPRINGS_BPM;
    const long beat = (long)MUSIC_RATE * 60 / bpm;
    const long bar = beat * BEATS;
    make_percussion(lib, boil);
    for (int b = 0; b < BARS; b++) {
        const Chord *chord = boil ? &BOIL_CHORDS[BOIL_PROG[b]] : &BATH_CHORDS[BATH_PROG[b]];
        const long start = (long)b * bar;
        for (int k = 0; k < 3; k++) {
            mix_pad_note(mix, start, chord->tone[k], boil ? 0.04f : 0.06f, 0.25f, 0.9f, (int)bar, (int)(0.4f * RATE));       /* the warm air over the water */
        }
        for (int s = 0; s < SLOTS; s++) {
            const long at = start + (long)s * beat / 2 + ((s % 2 == 1 && !boil) ? beat / 14 : 0);                            /* (the bath swings a little) */
            const int low = chord->tone[RIPPLE[s]] + 12;                                                                    /* the second marimba ripples */
            mix_place(mix, at, marimba(lib, &lib->soft[low], low, 0.14f, 0.5f), boil ? 0.22f : (s % 2 == 0 ? 0.2f : 0.14f), s % 2 ? 0.5f : -0.5f, 0.6f);
            const int tune = boil ? BOIL_LEAD[b][s] : BATH_LEAD[b][s];
            if (tune > 0) {
                mix_place(mix, at, marimba(lib, &lib->marimba[tune], tune, boil ? 0.2f : 0.34f, 1.0f), boil ? 0.52f : 0.5f, 0.1f, 0.65f);
                if (boil && s == 0) {
                    mix_place(mix, at + beat / 4, marimba(lib, &lib->marimba[tune], tune, 0.2f, 1.0f), 0.24f, -0.2f, 0.6f);   /* a double strike to open the bar */
                }
            }
            mix_place(mix, at, &lib->shaker, (s % 2 ? (boil ? 0.16f : 0.09f) : (boil ? 0.07f : 0.03f)), 0.35f, 0.25f);
            if (boil) {
                const int note = chord->bass + (s % 2 ? 12 : 0);                                                            /* the octave bounce */
                mix_place(mix, at, round_bass(lib, note), s % 2 ? 0.3f : 0.52f, 0.0f, 0.1f);
            }
        }
        for (int bt = 0; bt < BEATS; bt++) {
            const long at = start + (long)bt * beat;
            if (!boil && bt % 2 == 0) {
                mix_place(mix, at, round_bass(lib, chord->bass + (bt == 2 ? 7 : 0)), 0.5f, 0.0f, 0.12f);                     /* the gentle bass: root, then fifth */
            }
            if (bt % 2 == 0) {
                mix_place(mix, at, &lib->kick, boil ? 0.42f : 0.22f, 0.0f, 0.15f);
            } else {
                mix_place(mix, at, &lib->block, boil ? 0.34f : 0.16f, -0.3f, 0.5f);
            }
        }
        const int bubbles = boil ? 4 : 2;                                                                                  /* bubbles from the pools */
        for (int k = 0; k < bubbles; k++) {
            const int pick = (b * 5 + k * 3) % 3;
            const long at = start + ((long)((b * 7 + k * 11) % 16) * bar) / 16;
            mix_place(mix, at, &lib->bubble[pick], boil ? 0.13f : 0.1f, (k % 2 ? 0.7f : -0.7f) * (b % 2 ? 1.0f : 0.6f), 0.8f);
        }
    }
}

static bool render(Music *out, bool boil)
{
    const int frames = boil ? MUSIC_HOTSPRINGS_BOIL_FRAMES : MUSIC_HOTSPRINGS_FRAMES;
    out->data = NULL;
    out->frames = 0;
    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)frames * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, frames);
    if (ok) {
        arrange(&mix, lib, boil);
        ok = !lib->failed;
    }
    if (ok) {
        static const ReverbSpec room = { 1.2f, 0.84f, 0.3f, 0.018f, 0.034f, 220.0f };
        static const MasterSpec master = { 0.1f, 0.26f, 2.5f };
        mix_remove_dc(&mix);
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

bool music_hotsprings_render(Music *out)
{
    return render(out, false);
}

bool music_hotsprings_boil_render(Music *out)
{
    return render(out, true);
}
