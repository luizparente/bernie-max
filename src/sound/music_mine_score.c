/*
 * music_mine_score.[ch] - The score of Abandoned Mine's three tracks (see music_mine_score.h).
 */
#include "sound/music_mine_score.h"

#include <math.h>
#include <stdlib.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"

enum {
    LOOP = MUSIC_MINE_FRAMES,
    BEAT = MUSIC_MINE_SAMPLES_PER_BEAT,
    BAR = MUSIC_MINE_SAMPLES_PER_BEAT * MUSIC_MINE_BEATS_PER_BAR,
    BARS = MUSIC_MINE_BARS,
    SLOTS = 4
};

#define RATE ((float)MUSIC_RATE)

#define GAIN_DRONE   0.24f
#define GAIN_PAD     0.075f
#define GAIN_DRIP    0.42f
#define GAIN_SCRAPE  0.30f
#define GAIN_THUD    0.62f
#define GAIN_RATTLE  0.16f
#define GAIN_KNOCK   0.55f
#define GAIN_WARM    0.46f

typedef struct Chord {
    uint8_t tone[4];
} Chord;

enum { CH_EM, CH_C, CH_AM, CH_B, CHORD_COUNT };

static const Chord CHORDS[CHORD_COUNT] = {
    [CH_EM] = { { 40, 55, 59, 64 } },
    [CH_C] = { { 36, 55, 60, 64 } },
    [CH_AM] = { { 45, 57, 60, 64 } },
    [CH_B] = { { 47, 54, 59, 63 } },
};

static const uint8_t PROGRESSION[BARS] = { CH_EM, CH_EM, CH_C, CH_AM, CH_EM, CH_EM, CH_C, CH_B };

/* The drips: a beat a slot, a note (an octave or two over the chord) or 0 for none; uneven on purpose. */
static const int8_t DRIPS[BARS][SLOTS] = {
    { 0, 88, 0, 0 }, { 0, 0, 83, 0 }, { 91, 0, 0, 86 }, { 0, 0, 0, 84 },
    { 0, 83, 0, 0 }, { 88, 0, 0, 0 }, { 0, 0, 86, 0 }, { 0, 91, 0, 83 },
};

/* The warm line: a slow melody in the chords above (0 = rest, -1 = hold). */
static const int8_t WARM[BARS][SLOTS] = {
    { 64, -1, 67, -1 }, { 71, -1, -1, 69 }, { 67, -1, 64, -1 }, { 69, -1, -1, 0 },
    { 64, -1, 67, -1 }, { 71, -1, 74, -1 }, { 72, -1, 67, -1 }, { 66, -1, -1, 0 },
};

/* The cart's rail joints: eighths of the bar (8 a bar) where a knock falls. */
static const uint8_t KNOCKS[8] = { 1, 0, 1, 1, 0, 1, 0, 1 };

typedef struct Library {
    Tone drip[128];
    Tone warm[128];
    Tone scrape;
    Tone thud;
    Tone knock;
    Tone rattle;
    bool failed;
} Library;

static void library_free(Library *lib)
{
    for (int i = 0; i < 128; i++) {
        free(lib->drip[i].data);
        free(lib->warm[i].data);
    }
    free(lib->scrape.data);
    free(lib->thud.data);
    free(lib->knock.data);
    free(lib->rattle.data);
}

static const Tone *drip(Library *lib, int midi)
{
    Tone *tone = &lib->drip[midi];
    if (tone->data == NULL) {
        static const float ratio[3] = { 1.0f, 2.01f, 3.97f };          /* a bead of water: clear, fast to fade */
        static const float level[3] = { 1.0f, 0.3f, 0.08f };
        static const float decay[3] = { 1.0f, 0.4f, 0.2f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 2.0f, 3, ratio, level, decay, 0.35f);
    }
    return tone;
}

static const Tone *warm(Library *lib, int midi)
{
    Tone *tone = &lib->warm[midi];
    if (tone->data == NULL) {
        static const float ratio[4] = { 1.0f, 2.0f, 3.0f, 4.0f };      /* a soft woody voice, a lamp's glow in the dark */
        static const float level[4] = { 1.0f, 0.5f, 0.22f, 0.08f };
        static const float decay[4] = { 1.0f, 0.7f, 0.5f, 0.3f };
        lib->failed |= !kit_additive_tone(tone, dsp_midi_hz((float)midi), 4.0f, 4, ratio, level, decay, 1.6f);
    }
    return tone;
}

static void make_tones(Library *lib)
{
    lib->failed |= !kit_noise_tone(&lib->scrape, 4.0f, 500.0f, 3200.0f, 1.4f, 1.1f, 0x51d3u);
    lib->failed |= !kit_drum_tone(&lib->thud, 78.0f, 44.0f, 0.06f, 0.8f, 0.2f, 0.0f);
    lib->failed |= !kit_drum_tone(&lib->knock, 190.0f, 120.0f, 0.02f, 0.3f, 0.06f, 0.6f);
    lib->failed |= !kit_noise_tone(&lib->rattle, 0.3f, 2000.0f, 7000.0f, 0.0f, 0.03f, 0x7a11u);
}

/* The drone: low E and the B over it, whole cycles in the loop, swelling and sinking twice. */
static void drone(Mix *mix)
{
    static const struct { int cycles; float level; } partials[] = {
        { 1318, 1.00f },        /* E1 (41.2 Hz) */
        { 1319, 0.45f },        /* a hair sharp: it beats */
        { 1977, 0.42f },        /* B1 */
        { 2636, 0.24f },        /* E2 */
    };
    Rotor rotors[4];
    for (int i = 0; i < 4; i++) {
        rotors[i] = rotor_make((float)partials[i].cycles * RATE / (float)LOOP);
    }
    Rotor swell = rotor_make(2.0f * RATE / (float)LOOP);
    for (int n = 0; n < LOOP; n++) {
        float sum = 0.0f;
        for (int i = 0; i < 4; i++) {
            sum += partials[i].level * rotor_next(&rotors[i]);
        }
        const float level = GAIN_DRONE * (0.7f + 0.3f * rotor_next(&swell));
        mix_put(mix, n, sum * level, sum * level, 0.25f);
    }
}

static void arrange(Mix *mix, Library *lib, MineScore version)
{
    make_tones(lib);
    drone(mix);
    for (int bar = 0; bar < BARS; bar++) {
        const Chord *chord = &CHORDS[PROGRESSION[bar]];
        const long start = (long)bar * BAR;
        for (int k = 0; k < 4; k++) {
            mix_pad_note(mix, start, chord->tone[k], GAIN_PAD, 0.08f, 0.9f, BAR, (int)(1.0f * RATE));
        }
        mix_place(mix, start, &lib->thud, GAIN_THUD, 0.0f, 0.3f);               /* the low plod: beats one and three */
        mix_place(mix, start + 2L * BEAT, &lib->thud, GAIN_THUD * 0.7f, 0.0f, 0.3f);
        for (int slot = 0; slot < SLOTS; slot++) {
            if (DRIPS[bar][slot] > 0) {
                const long at = start + (long)slot * BEAT;
                mix_place(mix, at, drip(lib, DRIPS[bar][slot]), GAIN_DRIP, (slot & 1) ? 0.5f : -0.5f, 0.9f);
            }
            if (version == MINE_SCORE_WARM && WARM[bar][slot] > 0) {
                mix_place(mix, start + (long)slot * BEAT, warm(lib, WARM[bar][slot]), GAIN_WARM, 0.1f, 0.8f);
            }
        }
        if (version == MINE_SCORE_RAIL) {
            for (int eighth = 0; eighth < 8; eighth++) {
                const long at = start + (long)eighth * BEAT / 2;
                mix_place(mix, at, &lib->rattle, GAIN_RATTLE * (eighth & 1 ? 1.0f : 0.7f), eighth & 1 ? 0.4f : -0.4f, 0.25f);
                if (KNOCKS[eighth] != 0) {
                    mix_place(mix, at, &lib->knock, GAIN_KNOCK, 0.0f, 0.3f);
                }
            }
        }
    }
    mix_place(mix, 2L * BAR + BEAT, &lib->scrape, GAIN_SCRAPE, -0.4f, 0.6f);        /* a slow scrape of something heavy, far off */
    mix_place(mix, 6L * BAR + 2L * BEAT, &lib->scrape, GAIN_SCRAPE, 0.4f, 0.6f);
}

bool music_mine_score_render(Music *out, MineScore version)
{
    out->data = NULL;
    out->frames = 0;

    Mix mix = { NULL, NULL, NULL, 0 };
    Library *lib = calloc(1, sizeof *lib);
    int16_t *data = malloc((size_t)LOOP * 2 * sizeof *data);
    bool ok = lib != NULL && data != NULL && mix_init(&mix, LOOP);

    if (ok) {
        arrange(&mix, lib, version);
        ok = !lib->failed;
    }
    if (ok) {
        mix_remove_dc(&mix);
        static const ReverbSpec room = { 1.3f, 0.93f, 0.5f, 0.04f, 0.04f, 120.0f };
        static const MasterSpec master = { 0.092f, 0.24f, 1.2f };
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
