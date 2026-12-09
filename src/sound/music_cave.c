#include "sound/music_cave.h"

#include <math.h>
#include <stdlib.h>

#include "core/rng.h"
#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_CAVE_FRAMES,
    BEAT = MUSIC_CAVE_SAMPLES_PER_BEAT,
    BAR = MUSIC_CAVE_SAMPLES_PER_BEAT * MUSIC_CAVE_BEATS_PER_BAR,
    BARS = MUSIC_CAVE_BARS,
    SLOTS = 8,                      /* eighth notes in a bar */
    DRIPS = 14
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_DRONE      0.20f
#define GAIN_PAD        0.075f
#define GAIN_GHOST      0.030f
#define GAIN_MELODY     0.55f
#define GAIN_HEART      0.62f
#define GAIN_RUMBLE     0.85f
#define GAIN_CLANG      0.22f
#define GAIN_DRIP       0.20f

typedef struct Chord {
    uint8_t tone[4];
} Chord;

enum {
    CH_DM, CH_EB, CH_DIM, CH_BB, CH_GM, CH_A7, CHORD_COUNT
};

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_DM] = { { 50, 53, 57, 63 } },       /* Dm with the flat ninth on top */
    [CH_EB] = { { 51, 55, 58, 62 } },       /* Ebmaj7 over the D: the Phrygian shadow */
    [CH_DIM] = { { 50, 53, 56, 60 } },      /* Dm7b5 */
    [CH_BB] = { { 58, 62, 65, 69 } },       /* Bbmaj7 over the D */
    [CH_GM] = { { 55, 58, 62, 65 } },       /* Gm7 over the D */
    [CH_A7] = { { 57, 61, 67, 70 } },       /* A7b9, the leading tone clashing with the drone */
};

static const uint8_t PROGRESSION[BARS] = {
    CH_DM, CH_DM, CH_EB, CH_DIM, CH_BB, CH_GM, CH_EB, CH_A7, CH_DM, CH_DM, CH_EB, CH_DIM
};

/* The figure, an eighth note a slot: a note, 0 for a rest, -1 to hold the last. */
static const int8_t MELODY[BARS][SLOTS] = {
    { 74, -1, -1, -1, 77, -1, -1, -1 },     /* it begins on the first beat: a loop that opens on a bare drone feels slow to start */
    { 81, -1, -1, 80, -1, -1, 77, -1 },
    { 75, -1, -1, -1, 74, -1, -1, -1 },
    { 0, 0, 0, 0, 80, -1, -1, -1 },
    { 77, -1, -1, 74, -1, -1, 70, -1 },
    { 70, -1, 74, -1, 77, -1, -1, -1 },
    { 75, -1, -1, 79, -1, -1, 74, -1 },
    { 73, -1, -1, -1, -1, -1, 70, -1 },
    { 81, -1, -1, 80, -1, -1, 77, -1 },
    { 74, -1, -1, -1, -1, -1, 0, 0 },
    { 75, -1, -1, -1, 74, -1, -1, -1 },
    { 0, 0, 0, 0, 80, -1, -1, -1 },
};

typedef struct Library {
    Tone glass[128];
    Tone drip[3];
    Tone lub;
    Tone dub;
    Tone rumble;
    Tone clang;
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->glass[i].data);
    }
    for (int i = 0; i < 3; i++) {
        free(lib->drip[i].data);
    }
    free(lib->lub.data);
    free(lib->dub.data);
    free(lib->rumble.data);
    free(lib->clang.data);
}

static const Tone *glass(Library *lib, int midi)
{
    Tone *tone = &lib->glass[midi];
    if (tone->data == NULL) {
        /* A glass music box: the note, and the cold inharmonic partials of a struck bar. */
        static const float ratio[3] = { 1.0f, 2.756f, 5.404f };
        static const float level[3] = { 1.0f, 0.34f, 0.12f };
        static const float decay[3] = { 1.0f, 0.4f, 0.2f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 4.0f, 3, ratio, level, decay, 1.7f);
    }
    return tone;
}

static void make_tones(Library *lib)
{
    /* Water, a long way off: a short high plink whose pitch droops. */
    lib->failed |= !kit_drum_tone(&lib->drip[0], 2700.0f, 1900.0f, 0.04f, 0.5f, 0.07f, 0.0f);
    lib->failed |= !kit_drum_tone(&lib->drip[1], 2300.0f, 1600.0f, 0.05f, 0.5f, 0.09f, 0.0f);
    lib->failed |= !kit_drum_tone(&lib->drip[2], 3200.0f, 2300.0f, 0.03f, 0.5f, 0.06f, 0.0f);
    /* A heartbeat: lub, dub. */
    lib->failed |= !kit_drum_tone(&lib->lub, 78.0f, 40.0f, 0.06f, 0.9f, 0.22f, 0.0f);
    lib->failed |= !kit_drum_tone(&lib->dub, 66.0f, 38.0f, 0.06f, 0.8f, 0.17f, 0.0f);
    /* Something turning over under the rock: low noise that swells for three seconds and sinks. */
    lib->failed |= !kit_noise_tone(&lib->rumble, 9.0f, 28.0f, 150.0f, 3.2f, 1.5f, 0xc4fe1u);
    /* Metal, far away: the partials of a struck sheet, none of them harmonic. */
    static const float ratio[5] = { 1.0f, 2.76f, 5.4f, 8.93f, 11.34f };
    static const float level[5] = { 1.0f, 0.7f, 0.45f, 0.25f, 0.12f };
    static const float decay[5] = { 1.0f, 0.8f, 0.5f, 0.35f, 0.2f };
    lib->failed |= !kit_additive_tone(&lib->clang, dsp_midi_hz(56.0f), 8.0f, 5, ratio, level, decay, 2.6f);
}

/*
 * The drone: D two octaves and one octave under middle C, and a second D a hair away from the first that beats against it,
 * all sines of a whole number of cycles in the loop (so it ends where it began), swelling and sinking three times.
 */
static void drone(Mix *mix)
{
    static const struct { int cycles; float level; } partials[] = {
        { 4229, 1.00f },        /* D2 (73.4 Hz) */
        { 4231, 0.55f },        /* the same, a hair sharp: it beats once in 29 s */
        { 8458, 0.38f },        /* D3 */
        { 12687, 0.12f },       /* A4's neighbour: the fifth's fifth, a cold overtone */
    };
    Rotor rotors[4];
    for (int i = 0; i < 4; i++) {
        rotors[i] = rotor_make((float)partials[i].cycles * RATE / (float)LOOP);
    }
    Rotor swell = rotor_make(3.0f * RATE / (float)LOOP);
    for (int n = 0; n < LOOP; n++) {
        float sum = 0.0f;
        for (int i = 0; i < 4; i++) {
            sum += partials[i].level * rotor_next(&rotors[i]);
        }
        const float level = GAIN_DRONE * (0.7f + 0.3f * rotor_next(&swell));
        mix_put(mix, n, sum * level, sum * level, 0.35f);
    }
}

static long slot_start(int bar, int slot)
{
    return (long)bar * BAR + (long)slot * BEAT / 2;
}

static void arrange(Mix *mix, Library *lib)
{
    make_tones(lib);
    drone(mix);

    for (int bar = 0; bar < BARS; bar++) {
        const Chord *chord = &CHORDS[PROGRESSION[bar]];
        const long start = (long)bar * BAR;
        for (int k = 0; k < 4; k++) {
            mix_pad_note(mix, start, chord->tone[k], GAIN_PAD, 0.12f, 0.9f, BAR, (int)(1.1f * RATE));
        }
        for (int slot = 0; slot < SLOTS; slot++) {
            const int tune = MELODY[bar][slot];
            if (tune > 0) {
                const long at = slot_start(bar, slot);
                mix_place(mix, at, glass(lib, tune), GAIN_MELODY, 0.25f, 0.9f);
                mix_place(mix, at + BEAT, glass(lib, tune), GAIN_MELODY * 0.38f, -0.6f, 1.0f);
                mix_place(mix, at + 2L * BEAT + BEAT / 2, glass(lib, tune), GAIN_MELODY * 0.16f, 0.6f, 1.0f);
            }
        }

        /* On the tensest chords a cluster of high voices that do not agree. */
        if (PROGRESSION[bar] == CH_DIM || PROGRESSION[bar] == CH_A7) {
            static const int ghosts[3] = { 74, 75, 80 };
            for (int g = 0; g < 3; g++) {
                mix_pad_note(mix, start, ghosts[g] + 12, GAIN_GHOST, 0.9f, 1.0f, BAR, (int)(1.4f * RATE));
            }
        }

        /* The heartbeat comes in for the second third, and again for the last two bars. */
        if ((bar >= 4 && bar < 8) || bar >= 10) {
            for (int beat = 0; beat < 4; beat += 2) {
                const float level = GAIN_HEART * (bar < 8 ? 0.8f : 1.0f);
                mix_place(mix, start + (long)beat * BEAT, &lib->lub, level, 0.0f, 0.25f);
                mix_place(mix, start + (long)beat * BEAT + 9L * BEAT / 20, &lib->dub, level * 0.7f, 0.0f, 0.25f);
            }
        }
    }

    /* The rumble swells into the A7b9 and again into the last bars. */
    mix_place(mix, 5L * BAR, &lib->rumble, GAIN_RUMBLE, 0.0f, 0.3f);
    mix_place(mix, 9L * BAR, &lib->rumble, GAIN_RUMBLE * 0.8f, 0.0f, 0.3f);
    /* ...and, far off, something metal is struck. */
    mix_place(mix, 7L * BAR + 5L * BEAT / 2, &lib->clang, GAIN_CLANG, -0.7f, 1.0f);
    mix_place(mix, 11L * BAR + 3L * BEAT, &lib->clang, GAIN_CLANG * 0.8f, 0.7f, 1.0f);

    /* Drops of water at places fixed once and for all. */
    Rng rng;
    rng_seed(&rng, 0x0d71u);
    for (int i = 0; i < DRIPS; i++) {
        const long at = (long)rng_float(&rng, 0.0f, (float)LOOP);
        const float pan = rng_float(&rng, -0.9f, 0.9f);
        const float level = GAIN_DRIP * rng_float(&rng, 0.5f, 1.0f);
        mix_place(mix, at, &lib->drip[i % 3], level, pan, 1.0f);
        mix_place(mix, at + BEAT / 3, &lib->drip[i % 3], level * 0.4f, -pan, 1.0f);
    }
}

bool music_cave_render(Music *out)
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
        static const ReverbSpec room = { 1.5f, 0.935f, 0.42f, 0.040f, 0.040f, 140.0f };
        static const MasterSpec master = { 0.095f, 0.24f, 1.5f };
        mix_reverb(&mix, &room, 1.0f);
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
