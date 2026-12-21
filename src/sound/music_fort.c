/*
 * music_fort.[ch] - "Gates of Frost" (see music_fort.h).
 */
#include "sound/music_fort.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_FORT_FRAMES,
    BEAT = MUSIC_FORT_SAMPLES_PER_BEAT,
    BAR = MUSIC_FORT_SAMPLES_PER_BEAT * MUSIC_FORT_BEATS_PER_BAR,
    EIGHTH = MUSIC_FORT_SAMPLES_PER_BEAT / 2,
    SIXTEENTH = MUSIC_FORT_SAMPLES_PER_BEAT / 4,
    BARS = MUSIC_FORT_BARS,
    SLOTS = 8                       /* eighths in a bar */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_LEAD   0.34f
#define GAIN_HORN   0.30f
#define GAIN_BASS   0.46f
#define GAIN_BELL   0.18f
#define GAIN_KICK   0.74f
#define GAIN_SNARE  0.34f
#define GAIN_ROLL   0.16f

enum { CH_AM, CH_F, CH_G, CH_E, CH_DM, CHORD_COUNT };

typedef struct Chord {
    uint8_t root;                   /* the bass's note */
    uint8_t tone[3];                /* the horns' stab */
} Chord;

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_AM] = { 33, { 57, 60, 64 } },
    [CH_F] = { 29, { 57, 60, 65 } },
    [CH_G] = { 31, { 59, 62, 67 } },
    [CH_E] = { 28, { 56, 59, 64 } },
    [CH_DM] = { 38, { 57, 62, 65 } },
};

static const uint8_t PROGRESSION[BARS] = { CH_AM, CH_AM, CH_F, CH_G, CH_AM, CH_AM, CH_F, CH_E, CH_DM, CH_DM, CH_AM, CH_AM, CH_F, CH_G, CH_AM, CH_E };

/* The tune, an eighth a slot: a note, 0 for a rest, -1 to let the last ring on. A march: the dotted heads of the phrases on the beat, a climb in the third line, and the last bar leads back into the first. */
static const int8_t MELODY[BARS][SLOTS] = {
    { 69, -1, 72, -1, 76, -1, 72, 69 },
    { 71, -1, 72, -1, 74, -1, 72, 0 },
    { 77, -1, 76, -1, 72, -1, 69, 72 },
    { 71, -1, 74, -1, 79, -1, 74, 71 },
    { 69, -1, 72, -1, 76, -1, 81, 76 },
    { 77, -1, 76, -1, 72, -1, 76, -1 },
    { 74, -1, 77, -1, 81, -1, 77, 74 },
    { 76, -1, 80, -1, 83, -1, 80, 76 },
    { 74, -1, 77, -1, 81, -1, 77, 74 },
    { 76, -1, 77, -1, 81, -1, 84, 81 },
    { 81, -1, 76, -1, 72, -1, 76, 81 },
    { 81, -1, -1, 76, 81, -1, -1, 0 },
    { 77, -1, 81, -1, 84, -1, 81, 77 },
    { 79, -1, 83, -1, 86, -1, 83, 79 },
    { 81, -1, 84, -1, 88, -1, 84, 81 },
    { 83, -1, 80, -1, 76, -1, 71, 0 },
};

typedef struct Library {
    Tone lead[128];
    Tone horn[128];
    Tone bass[128];
    Tone bell[2];
    Tone kick;
    Tone snare;
    Tone roll;
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->lead[i].data);
        free(lib->horn[i].data);
        free(lib->bass[i].data);
    }
    free(lib->bell[0].data);
    free(lib->bell[1].data);
    free(lib->kick.data);
    free(lib->snare.data);
    free(lib->roll.data);
}

/* A square wave from its odd partials: the 8-bit lead, plucked by a gentle decay. */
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

/* A brass horn: every partial, the low ones strong, a short blat that holds. */
static const Tone *horn(Library *lib, int midi, float seconds)
{
    Tone *slot = &lib->horn[midi & 127];
    if (slot->data == NULL) {
        static const float ratio[6] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f };
        static const float level[6] = { 1.0f, 0.8f, 0.55f, 0.38f, 0.22f, 0.12f };
        static const float decay[6] = { 1.0f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), seconds, 6, ratio, level, decay, 0.7f);
    }
    return slot;
}

static void make_tones(Library *lib)
{
    lib->failed |= !kit_noise_tone(&lib->bell[0], 0.34f, 5200.0f, 11000.0f, 0.0f, 0.07f, 0x5f11u);           /* sleigh bells shaken: a short hiss of highs... */
    lib->failed |= !kit_noise_tone(&lib->bell[1], 0.5f, 3600.0f, 9000.0f, 0.0f, 0.14f, 0x2f07u);            /* ...and a longer jingle */
    lib->failed |= !kit_drum_tone(&lib->kick, 150.0f, 48.0f, 0.045f, 0.4f, 0.12f, 0.35f);
    lib->failed |= !kit_noise_tone(&lib->snare, 0.3f, 1500.0f, 8500.0f, 0.0f, 0.09f, 0x73f5u);               /* the snare: the drum corps' */
    lib->failed |= !kit_noise_tone(&lib->roll, 0.14f, 1700.0f, 9000.0f, 0.0f, 0.04f, 0x73f6u);              /* a single tap of a roll */
}

static void arrange(Mix *mix, Library *lib, int intensity)
{
    make_tones(lib);
    for (int bar = 0; bar < BARS; bar++) {
        const Chord *chord = &CHORDS[PROGRESSION[bar]];
        const long start = (long)bar * BAR;
        /* The tune: the lead in all three (an octave up in the fanfare, an octave down and only in every other bar in the tense run), the horns doubling it in the fanfare. */
        if (intensity != 1 || bar % 2 == 0) {
            for (int slot = 0; slot < SLOTS; slot++) {
                const int tune = MELODY[bar][slot];
                if (tune > 0) {
                    const int note = intensity == 2 ? tune + 12 : (intensity == 1 ? tune - 12 : tune);
                    mix_place(mix, start + (long)slot * EIGHTH, square(lib, &lib->lead[note & 127], note, 0.9f, 0.34f), intensity == 1 ? GAIN_LEAD * 0.7f : GAIN_LEAD, 0.15f, 0.3f);
                    if (intensity == 2) {
                        mix_place(mix, start + (long)slot * EIGHTH, horn(lib, tune, 0.5f), GAIN_HORN * 0.8f, -0.15f, 0.3f);
                    }
                }
            }
        }
        /* The pulse bass: the root on the beat and the octave on the off-beat (every eighth when tense, a driving ostinato). */
        for (int slot = 0; slot < SLOTS; slot++) {
            const int note = slot % 2 == 0 ? chord->root : chord->root + 12;
            if (slot % 2 == 0 || intensity == 1) {
                mix_place(mix, start + (long)slot * EIGHTH, square(lib, &lib->bass[note & 127], note, 0.5f, 0.12f), GAIN_BASS * (slot % 2 == 0 ? 1.0f : 0.55f), 0.0f, 0.1f);
            }
        }
        /* The horn stabs: on the head of every fourth bar (march), on one of every bar, low (tense), on one and three (fanfare). */
        for (int beat = 0; beat < 4; beat += 2) {
            const bool stab = intensity == 2 ? true : (intensity == 1 ? beat == 0 : (beat == 0 && bar % 4 == 0));
            if (stab) {
                for (int k = 0; k < 3; k++) {
                    const int note = chord->tone[k] + (intensity == 1 ? -12 : 0);
                    mix_place(mix, start + (long)beat * BEAT, horn(lib, note, 0.5f), GAIN_HORN * (intensity == 1 ? 0.7f : 1.0f), (float)(k - 1) * 0.3f, 0.35f);
                }
            }
        }
        /* The drum corps: the kick on one and three (every beat in the fanfare), the snare on two and four, a roll to close every fourth bar (a steady quiet one all through the tense run). */
        for (int beat = 0; beat < 4; beat++) {
            const long at = start + (long)beat * BEAT;
            if (intensity != 1 && (beat % 2 == 0 || intensity == 2)) {
                mix_place(mix, at, &lib->kick, GAIN_KICK, 0.0f, 0.1f);
            }
            if (beat % 2 == 1 && intensity != 1) {
                mix_place(mix, at, &lib->snare, GAIN_SNARE, 0.05f, 0.35f);
            }
        }
        if (intensity == 1) {
            mix_place(mix, start, &lib->kick, GAIN_KICK * 0.8f, 0.0f, 0.1f);
            for (int s = 0; s < 16; s++) {
                mix_place(mix, start + (long)s * SIXTEENTH, &lib->roll, GAIN_ROLL * (s % 4 == 0 ? 1.0f : 0.6f), s % 2 ? 0.3f : -0.3f, 0.3f);
            }
        } else if (bar % 4 == 3) {
            for (int s = 8; s < 16; s++) {                                                  /* the roll: sixteenths over the last two beats, swelling */
                mix_place(mix, start + (long)s * SIXTEENTH, &lib->roll, GAIN_ROLL * (0.5f + (float)(s - 8) * 0.1f), s % 2 ? 0.3f : -0.3f, 0.3f);
            }
        }
        /* Sleigh bells: on the off-beats (march), none (tense), every eighth (fanfare). */
        if (intensity != 1) {
            for (int slot = intensity == 2 ? 0 : 1; slot < SLOTS; slot += intensity == 2 ? 1 : 2) {
                mix_place(mix, start + (long)slot * EIGHTH, &lib->bell[slot % 4 == 3 ? 1 : 0], GAIN_BELL, slot % 2 ? 0.4f : -0.4f, 0.25f);
            }
        }
    }
}

bool music_fort_render(Music *out, int intensity)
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
        static const ReverbSpec room = { 1.1f, 0.84f, 0.42f, 0.02f, 0.05f, 160.0f };
        static const MasterSpec master = { 0.105f, 0.26f, 1.6f };
        mix_reverb(&mix, &room, 0.8f);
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

bool music_fort_march_render(Music *out)
{
    return music_fort_render(out, 0);
}

bool music_fort_tense_render(Music *out)
{
    return music_fort_render(out, 1);
}

bool music_fort_fanfare_render(Music *out)
{
    return music_fort_render(out, 2);
}
