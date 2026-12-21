/*
 * music_stables_score.[ch] - The score of Reindeer Stables' two tracks (see music_stables_score.h).
 */
#include "sound/music_stables_score.h"

#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_STABLES_FRAMES,
    BEAT = MUSIC_STABLES_SAMPLES_PER_BEAT,
    BAR = MUSIC_STABLES_SAMPLES_PER_BEAT * MUSIC_STABLES_BEATS_PER_BAR,
    BARS = MUSIC_STABLES_BARS,
    SLOTS = 8                       /* eighth notes in a bar of 4/4 */
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_PAD     0.07f
#define GAIN_BASS    0.55f
#define GAIN_FIDDLE  0.34f
#define GAIN_STRING2 0.24f
#define GAIN_STRUM   0.20f
#define GAIN_BELLS   0.11f
#define GAIN_KICK    0.85f
#define GAIN_SNARE   0.32f
#define GAIN_DRONE   0.30f

typedef struct Chord {
    uint8_t bass;
    uint8_t tone[4];
} Chord;

enum {
    CH_G, CH_C, CH_D, CH_EM, CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_G] = { 43, { 55, 59, 62, 67 } },        /* G */
    [CH_C] = { 48, { 55, 60, 64, 67 } },        /* C */
    [CH_D] = { 50, { 57, 62, 66, 69 } },        /* D */
    [CH_EM] = { 40, { 52, 55, 59, 64 } },       /* E minor */
};

static const uint8_t PROGRESSION[BARS] = {
    CH_G, CH_G, CH_C, CH_G, CH_G, CH_EM, CH_D, CH_D,
    CH_G, CH_C, CH_G, CH_EM, CH_C, CH_D, CH_G, CH_G
};

/* The tune, an eighth a slot: a note, 0 for a rest, -1 to hold the last. */
static const int8_t MELODY[BARS][SLOTS] = {
    { 74, -1, 79, -1, 78, 79, 74, -1 },
    { 71, -1, 74, -1, 79, -1, -1, -1 },
    { 76, -1, 72, -1, 76, 79, 76, -1 },
    { 74, -1, 71, -1, 67, 71, 74, -1 },
    { 74, -1, 79, -1, 83, -1, 81, 79 },
    { 76, -1, 79, -1, 76, 74, 71, -1 },
    { 74, -1, 78, -1, 81, 78, 74, -1 },
    { 78, -1, 74, -1, 69, -1, -1, -1 },
    { 79, -1, 83, -1, 86, -1, 83, 79 },
    { 84, -1, 79, -1, 76, -1, 79, 84 },
    { 83, -1, 79, -1, 74, 79, 83, -1 },
    { 79, -1, 76, -1, 71, 76, 79, -1 },
    { 76, -1, 79, -1, 84, -1, 79, 76 },
    { 74, 78, 81, -1, 78, -1, 74, -1 },
    { 79, -1, 74, -1, 71, -1, 74, 79 },
    { 79, -1, -1, -1, -1, -1, -1, -1 },
};

typedef struct Library {
    Tone fiddle[128];
    Tone string2[128];
    Tone pluck[128];
    Tone strum[128];
    Tone bells[2];
    Tone kick;
    Tone snare;
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->fiddle[i].data);
        free(lib->string2[i].data);
        free(lib->pluck[i].data);
        free(lib->strum[i].data);
    }
    free(lib->bells[0].data);
    free(lib->bells[1].data);
    free(lib->kick.data);
    free(lib->snare.data);
}

/* A bowed string: a bright run of harmonics (a sawtooth's), singing a while. `detune` is the second string's, a hair sharp. */
static const Tone *fiddle(Library *lib, Tone *slot, int midi, float detune)
{
    if (slot->data == NULL) {
        static const float ratio[7] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 8.0f };
        static const float level[7] = { 1.0f, 0.7f, 0.55f, 0.38f, 0.28f, 0.16f, 0.08f };
        static const float decay[7] = { 1.0f, 1.0f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi) * detune, 1.2f, 7, ratio, level, decay, 0.55f);
    }
    return slot;
}

/* A plucked string: a quick bright attack that dies to a round body (the bass, and the strummed guitar a little brighter). */
static const Tone *pluck(Library *lib, Tone *slot, int midi, float seconds, float tau)
{
    if (slot->data == NULL) {
        static const float ratio[4] = { 1.0f, 2.0f, 3.0f, 4.0f };
        static const float level[4] = { 1.0f, 0.55f, 0.3f, 0.14f };
        static const float decay[4] = { 1.0f, 0.5f, 0.3f, 0.2f };
        lib->failed |= !kit_additive_tone(slot, dsp_midi_hz((float)midi), seconds, 4, ratio, level, decay, tau);
        kit_add_click(slot, 0.12f, 0.01f, 0x57a8u + (uint32_t)midi);
    }
    return slot;
}

static void make_tones(Library *lib)
{
    lib->failed |= !kit_noise_tone(&lib->bells[0], 0.14f, 6500.0f, 13000.0f, 0.004f, 0.04f, 0x5b11u);
    lib->failed |= !kit_noise_tone(&lib->bells[1], 0.14f, 5800.0f, 12000.0f, 0.004f, 0.045f, 0x5b12u);
    lib->failed |= !kit_drum_tone(&lib->kick, 110.0f, 48.0f, 0.05f, 0.4f, 0.1f, 0.0f);
    lib->failed |= !kit_noise_tone(&lib->snare, 0.22f, 1400.0f, 6500.0f, 0.001f, 0.06f, 0x5b21u);
}

static long slot_start(int bar, int slot)
{
    return (long)bar * BAR + (long)slot * BEAT / 2;
}

static void arrange(Mix *mix, Library *lib, bool tight)
{
    make_tones(lib);
    for (int bar = 0; bar < BARS; bar++) {
        const Chord *chord = &CHORDS[PROGRESSION[bar]];
        const long start = (long)bar * BAR;

        for (int k = 0; k < 4; k++) {
            mix_pad_note(mix, start, chord->tone[k], GAIN_PAD, 0.15f, 0.9f, BAR, (int)(0.6f * RATE));
        }
        /* The oom-pah: the root on the first beat and the fifth on the third; the guitar strums its chord on the off-beats. */
        mix_place(mix, start, pluck(lib, &lib->pluck[chord->bass], chord->bass, 1.0f, 0.35f), GAIN_BASS, 0.0f, 0.2f);
        mix_place(mix, start + 2L * BEAT, pluck(lib, &lib->pluck[chord->bass + 7], chord->bass + 7, 1.0f, 0.3f), GAIN_BASS * 0.75f, 0.0f, 0.2f);
        for (int beat = 1; beat < 4; beat += 2) {
            for (int k = 0; k < 4; k++) {
                const int note = chord->tone[k];
                mix_place(mix, start + (long)beat * BEAT + (long)k * (BEAT / 40), pluck(lib, &lib->strum[note], note, 0.5f, 0.12f), GAIN_STRUM, -0.2f + 0.14f * (float)k, 0.4f);
            }
        }

        for (int slot = 0; slot < SLOTS; slot++) {
            const int tune = MELODY[bar][slot];
            const long at = slot_start(bar, slot);
            if (tune > 0) {
                const float forward = tight ? 1.25f : 1.0f;
                mix_place(mix, at, fiddle(lib, &lib->fiddle[tune], tune, 1.0f), GAIN_FIDDLE * forward, -0.15f, 0.6f);
                mix_place(mix, at, fiddle(lib, &lib->string2[tune], tune, 1.004f), GAIN_STRING2 * forward, 0.2f, 0.6f);    /* the second string, a hair sharp: it shimmers */
            }
            /* The sleigh bells jingle on every eighth, the off-beats a little softer, one hand and then the other. */
            mix_place(mix, at, &lib->bells[slot & 1], GAIN_BELLS * (tight ? 1.2f : 1.0f) * ((slot & 1) ? 0.6f : 1.0f), (slot & 2) ? 0.45f : -0.45f, 0.35f);
            if (tight) {
                if (slot % 2 == 0) {                                            /* an eighth-note bass pulse */
                    mix_place(mix, at, pluck(lib, &lib->pluck[chord->bass], chord->bass, 1.0f, 0.35f), GAIN_BASS * 0.45f, 0.0f, 0.2f);
                }
                if (slot % 2 == 0) {                                            /* the kick on every beat... */
                    mix_place(mix, at, &lib->kick, GAIN_KICK * (slot == 0 ? 1.0f : 0.8f), 0.0f, 0.15f);
                }
                if (slot == 2 || slot == 6) {                                   /* ...and the snare on the second and fourth */
                    mix_place(mix, at, &lib->snare, GAIN_SNARE, 0.1f, 0.3f);
                }
            }
        }
        if (tight) {
            mix_place(mix, start, pluck(lib, &lib->pluck[chord->bass + 19], chord->bass + 19, 1.2f, 0.9f), GAIN_DRONE, 0.0f, 0.4f);   /* a droning fifth, two octaves up the root's */
        }
    }
}

bool music_stables_score_render(Music *out, bool tight)
{
    out->data = NULL;
    out->frames = 0;

    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)LOOP * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, LOOP);

    if (ok) {
        arrange(&mix, lib, tight);
        ok = !lib->failed;
    }
    if (ok) {
        mix_remove_dc(&mix);
        static const ReverbSpec room = { 1.1f, 0.84f, 0.35f, 0.025f, 0.03f, 140.0f };
        static const MasterSpec master = { 0.105f, 0.26f, 2.0f };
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
