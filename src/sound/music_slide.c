/*
 * music_slide.[ch] - "Downhill Rush" (see music_slide.h).
 */
#include "sound/music_slide.h"

#include <math.h>
#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_SLIDE_FRAMES,
    BEAT = MUSIC_SLIDE_SAMPLES_PER_BEAT,
    BAR = MUSIC_SLIDE_SAMPLES_PER_BEAT * MUSIC_SLIDE_BEATS_PER_BAR,
    EIGHTH = MUSIC_SLIDE_SAMPLES_PER_BEAT / 2,
    SIXTEENTH = MUSIC_SLIDE_SAMPLES_PER_BEAT / 4,
    BARS = MUSIC_SLIDE_BARS,
    SLOTS = 8                       /* eighths in a bar */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_LEAD    0.36f
#define GAIN_BASS    0.46f
#define GAIN_ARP     0.13f
#define GAIN_BELL    0.20f
#define GAIN_KICK    0.78f
#define GAIN_SNARE   0.40f
#define GAIN_SUB     0.30f
#define GAIN_RUMBLE  0.55f

enum { CH_D, CH_A, CH_BM, CH_G, CHORD_COUNT };

typedef struct Chord {
    uint8_t root;                   /* the bass's note */
    uint8_t tone[3];                /* the arpeggio's notes */
} Chord;

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_D] = { 38, { 62, 66, 69 } },
    [CH_A] = { 33, { 61, 64, 69 } },
    [CH_BM] = { 35, { 62, 66, 71 } },
    [CH_G] = { 31, { 62, 67, 71 } },
};

static const uint8_t PROGRESSION[BARS] = { CH_D, CH_A, CH_BM, CH_G, CH_D, CH_A, CH_G, CH_A, CH_D, CH_A, CH_BM, CH_G, CH_D, CH_A, CH_G, CH_A };

/* A note per eighth: a note, 0 for a rest, -1 to let the last ring on. The second eight bars lift the tune an octave in places, and the last bar leads back into the first. */
static const int8_t MELODY[BARS][SLOTS] = {
    { 74, -1, 78, -1, 81, -1, 78, 76 },
    { 76, -1, 81, -1, 85, -1, 81, 76 },
    { 78, -1, 83, -1, 86, -1, 83, 78 },
    { 79, -1, 83, -1, 79, -1, 74, 76 },
    { 78, -1, 81, -1, 86, -1, 81, 78 },
    { 85, -1, 81, -1, 76, -1, 81, 85 },
    { 83, -1, 79, -1, 83, 86, -1, -1 },
    { 85, -1, -1, 81, 85, -1, -1, 0 },
    { 86, -1, 90, -1, 93, -1, 90, 88 },
    { 88, -1, 93, -1, 97, -1, 93, 88 },
    { 90, -1, 95, -1, 98, -1, 95, 90 },
    { 91, -1, 95, -1, 91, -1, 86, 88 },
    { 90, -1, 93, -1, 98, -1, 93, 90 },
    { 97, -1, 93, -1, 88, -1, 93, 97 },
    { 95, -1, 91, -1, 95, 98, -1, -1 },
    { 85, -1, 81, -1, 76, -1, 78, 0 },
};

typedef struct Library {
    Tone lead[128];
    Tone bass[128];
    Tone arp[128];
    Tone bell[2];
    Tone kick;
    Tone snare;
    Tone rumble;
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->lead[i].data);
        free(lib->bass[i].data);
        free(lib->arp[i].data);
    }
    free(lib->bell[0].data);
    free(lib->bell[1].data);
    free(lib->kick.data);
    free(lib->snare.data);
    free(lib->rumble.data);
}

/* A square wave from its odd partials: the 8-bit lead, pulled down by a gentle decay so it plucks. */
static const Tone *square(Library *lib, Tone *slot, int midi, float seconds, float tau)
{
    if (slot->data == NULL) {
        static const float ratio[4] = { 1.0f, 3.0f, 5.0f, 7.0f };
        static const float level[4] = { 1.0f, 0.33f, 0.2f, 0.14f };
        static const float decay[4] = { 1.0f, 0.8f, 0.6f, 0.5f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), seconds, 4, ratio, level, decay, tau);
    }
    return slot;
}

static void make_tones(Library *lib)
{
    lib->failed |= !kit_noise_tone(&lib->bell[0], 0.34f, 5200.0f, 11000.0f, 0.0f, 0.07f, 0x5b11u);           /* a sleigh bell shaken: a short hiss of highs... */
    lib->failed |= !kit_noise_tone(&lib->bell[1], 0.5f, 3600.0f, 9000.0f, 0.0f, 0.14f, 0x2e07u);            /* ...and a longer jingle */
    lib->failed |= !kit_drum_tone(&lib->kick, 150.0f, 48.0f, 0.045f, 0.4f, 0.12f, 0.35f);
    lib->failed |= !kit_noise_tone(&lib->snare, 0.3f, 1400.0f, 8000.0f, 0.0f, 0.08f, 0x73a5u);
    lib->failed |= !kit_noise_tone(&lib->rumble, 9.0f, 22.0f, 130.0f, 4.5f, 3.2f, 0x6bb3u);
}

static Tone *slot_of(Tone *bank, int midi)
{
    return &bank[midi & 127];
}

/* The sub-bass: D1 and a hair sharp of it (it beats), sines of a whole number of cycles in the loop so there is no seam, swelling with the rumble. */
static void sub_drone(Mix *mix)
{
    static const struct { int cycles; float level; } partials[] = {
        { 940, 1.00f },         /* D1 (36.7 Hz) */
        { 941, 0.55f },
        { 1881, 0.30f },        /* D2 */
    };
    Rotor rotors[3];
    for (int i = 0; i < 3; i++) {
        rotors[i] = rotor_make((float)partials[i].cycles * RATE / (float)LOOP);
    }
    Rotor swell = rotor_make(4.0f * RATE / (float)LOOP);
    for (int n = 0; n < LOOP; n++) {
        float sum = 0.0f;
        for (int i = 0; i < 3; i++) {
            sum += partials[i].level * rotor_next(&rotors[i]);
        }
        const float level = GAIN_SUB * (0.7f + 0.3f * rotor_next(&swell));
        mix_put(mix, n, sum * level, sum * level, 0.05f);
    }
}

static void arrange(Mix *mix, Library *lib, int intensity)
{
    make_tones(lib);
    for (int bar = 0; bar < BARS; bar++) {
        const Chord *chord = &CHORDS[PROGRESSION[bar]];
        const long start = (long)bar * BAR;
        /* The lead: the tune, the same in every intensity. */
        for (int slot = 0; slot < SLOTS; slot++) {
            const int tune = MELODY[bar][slot];
            if (tune > 0) {
                mix_place(mix, start + (long)slot * EIGHTH, square(lib, slot_of(lib->lead, tune), tune, 1.0f, 0.34f), GAIN_LEAD, 0.15f, 0.3f);
            }
        }
        /* The pulse bass: the root on the beat and again an octave up on the off-beat eighths. */
        for (int slot = 0; slot < SLOTS; slot++) {
            const int note = slot % 2 == 0 ? chord->root : chord->root + 12;
            if (slot % 2 == 0 || intensity > 0) {
                mix_place(mix, start + (long)slot * EIGHTH, square(lib, slot_of(lib->bass, note), note, 0.5f, 0.12f), GAIN_BASS * (slot % 2 == 0 ? 1.0f : 0.6f), 0.0f, 0.1f);
            }
        }
        /* Sleigh bells: on the off-beats when calm, on every eighth from the Icefall, doubled in the avalanche's run. */
        for (int slot = intensity == 0 ? 1 : 0; slot < SLOTS; slot += intensity == 0 ? 2 : 1) {
            const long at = start + (long)slot * EIGHTH;
            mix_place(mix, at, &lib->bell[slot % 4 == 3 ? 1 : 0], GAIN_BELL, slot % 2 ? 0.4f : -0.4f, 0.25f);
            if (intensity == 2) {
                mix_place(mix, at + SIXTEENTH, &lib->bell[0], GAIN_BELL * 0.7f, slot % 2 ? -0.4f : 0.4f, 0.25f);
            }
        }
        if (intensity >= 1) {
            for (int beat = 0; beat < 4; beat++) {                                       /* the kick on every beat; the snare on two and four */
                const long at = start + (long)beat * BEAT;
                mix_place(mix, at, &lib->kick, GAIN_KICK, 0.0f, 0.1f);
                if (intensity == 2) {
                    mix_place(mix, at + EIGHTH, &lib->kick, GAIN_KICK * 0.6f, 0.0f, 0.1f);
                }
                if (beat % 2 == 1) {
                    mix_place(mix, at, &lib->snare, GAIN_SNARE, 0.05f, 0.35f);
                }
            }
            for (int s = 0; s < 16; s++) {                                               /* the arpeggio's sixteenths */
                const int note = chord->tone[s % 3] + (s % 6 >= 3 ? 12 : 0);
                mix_place(mix, start + (long)s * SIXTEENTH, square(lib, slot_of(lib->arp, note), note, 0.2f, 0.05f), GAIN_ARP, s % 2 ? 0.5f : -0.5f, 0.3f);
            }
        }
    }
    if (intensity == 2) {
        sub_drone(mix);
        for (int bar = 0; bar < BARS; bar += 4) {
            mix_place(mix, (long)bar * BAR, &lib->rumble, GAIN_RUMBLE, 0.0f, 0.3f);
        }
    }
}

bool music_slide_render(Music *out, int intensity)
{
    out->data = NULL;
    out->frames = 0;
    if (intensity < 0 || intensity > 2) {
        return false;
    }

    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)LOOP * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, LOOP);

    if (ok) {
        arrange(&mix, lib, intensity);
        ok = !lib->failed;
    }
    if (ok) {
        mix_remove_dc(&mix);
        static const ReverbSpec room = { 1.0f, 0.82f, 0.45f, 0.012f, 0.05f, 160.0f };
        static const MasterSpec master = { 0.105f, 0.26f, 1.6f };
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

bool music_slide_calm_render(Music *out)
{
    return music_slide_render(out, 0);
}

bool music_slide_steep_render(Music *out)
{
    return music_slide_render(out, 1);
}

bool music_slide_avalanche_render(Music *out)
{
    return music_slide_render(out, 2);
}
