/*
 * music_crypt.[ch] - The catacombs and the Witch's fight (see music_crypt.h).
 */
#include "sound/music_crypt.h"

#include "sound/music_finale_band.h"

#define RATE ((float)MUSIC_RATE)

typedef struct Chord {
    uint8_t bass, tone[3];
} Chord;

/* ---- Secret Catacombs ---- */

static const Chord k_down[8] = {
    { 38, { 50, 53, 57 } }, { 38, { 50, 53, 57 } }, { 34, { 50, 53, 58 } }, { 33, { 49, 52, 57 } },
    { 38, { 50, 53, 57 } }, { 31, { 50, 55, 58 } }, { 39, { 51, 55, 58 } }, { 33, { 49, 52, 57 } },
};

/* The drops: which eighth of each two bars they fall on, and their notes (0: none). */
static const uint8_t k_drops[16] = { 0, 0, 81, 0, 0, 0, 74, 0, 0, 77, 0, 0, 0, 0, 0, 76 };

static void catacombs(Mix *mix, Band *band)
{
    const long beat = (long)MUSIC_RATE * 60 / MUSIC_CATACOMBS_BPM, bar = beat * 4;
    for (int b = 0; b < MUSIC_CRYPT_BARS; b++) {
        const Chord *c = &k_down[b % 8];
        const long start = (long)b * bar;
        for (int k = 0; k < 3; k++) {
            mix_pad_note(mix, start, c->tone[k], 0.05f, 0.12f, 0.9f, (int)bar, (int)(0.9f * RATE));
        }
        mix_pad_note(mix, start, c->bass, 0.12f, 0.08f, 0.5f, (int)bar, (int)(0.7f * RATE));      /* the drone */
        mix_place(mix, start, &band->heart, 0.5f, 0.0f, 0.2f);
        mix_place(mix, start + beat / 2, &band->heart, 0.3f, 0.0f, 0.2f);
        for (int s = 0; s < 8; s++) {
            const int drop = k_drops[(b % 2) * 8 + s];
            if (drop != 0) {
                band_play(mix, band, BAND_HARP, start + (long)s * beat / 2, drop - (b % 8 >= 4 ? 2 : 0), 0.26f, (s & 1) ? 0.7f : -0.6f, 1.0f);
            }
        }
        if (b % 4 == 0) {
            band_play(mix, band, BAND_BELL, start + 2 * beat, c->bass + 24, 0.2f, -0.2f, 1.0f);
        }
        if (b % 8 == 7) {                                                       /* three notes climbing that never arrive */
            for (int k = 0; k < 3; k++) {
                band_play(mix, band, BAND_CELESTA, start + 2 * beat + (long)k * beat / 2, 69 + 3 * k + (k == 2), 0.2f, 0.3f, 0.9f);
            }
        }
    }
}

/* ---- The Witch's Fury ---- */

static const Chord k_fury[8] = {
    { 40, { 52, 55, 59 } }, { 40, { 52, 55, 59 } }, { 41, { 53, 57, 60 } }, { 40, { 52, 55, 59 } },
    { 36, { 52, 55, 60 } }, { 38, { 54, 57, 62 } }, { 41, { 53, 57, 60 } }, { 35, { 51, 54, 59 } },
};

static const int8_t k_shriek[8][8] = {
    { 76, 0, 76, 77, 76, 0, 71, 0 }, { 79, 0, 77, 0, 76, 71, 72, 71 }, { 77, 0, 77, 79, 81, 0, 77, 0 }, { 76, -1, -1, 0, 71, 74, 76, 79 },
    { 84, 0, 83, 0, 79, 0, 76, 0 }, { 81, 0, 78, 0, 74, 78, 81, 0 }, { 89, 0, 88, 0, 84, 81, 77, 0 }, { 83, -1, 78, -1, 75, 78, 83, 87 },
};

static void witch(Mix *mix, Band *band)
{
    const long beat = (long)MUSIC_RATE * 60 / MUSIC_WITCH_BPM, bar = beat * 4;
    for (int b = 0; b < MUSIC_CRYPT_BARS; b++) {
        const Chord *c = &k_fury[b % 8];
        const long start = (long)b * bar;
        for (int k = 0; k < 3; k++) {
            mix_pad_note(mix, start, c->tone[k], 0.045f, 0.45f, 0.6f, (int)bar, (int)(0.08f * RATE));
        }
        for (int s = 0; s < 8; s++) {
            const long at = start + (long)s * beat / 2;
            band_play(mix, band, BAND_BASS, at, c->bass + (s == 3 || s == 7 ? 12 : 0), s % 2 == 0 ? 0.42f : 0.3f, 0.0f, 0.1f);
            const int tune = k_shriek[b % 8][s];
            if (tune > 0) {
                band_play(mix, band, BAND_HARP, at, tune, 0.44f, 0.18f, 0.4f);
                if (b >= 8) {
                    band_play(mix, band, BAND_CELESTA, at, tune + 12, 0.14f, -0.3f, 0.5f);
                }
            }
            if (s % 2 == 1) {
                for (int k = 0; k < 3; k++) {
                    band_play(mix, band, BAND_HARP, at + k * 90, c->tone[k], 0.1f, -0.5f + 0.2f * (float)k, 0.3f);
                }
            }
        }
        for (int bt = 0; bt < 4; bt++) {
            mix_place(mix, start + (long)bt * beat, bt % 2 == 0 ? &band->timpani : &band->brush, bt % 2 == 0 ? 0.4f : 0.3f, 0.0f, 0.25f);
        }
        if (b % 4 == 3) {
            for (int s = 0; s < 4; s++) {
                mix_place(mix, start + 3 * beat + (long)s * beat / 4, &band->timpani, 0.2f + 0.07f * (float)s, 0.0f, 0.3f);
            }
            band_play(mix, band, BAND_BELL, start, c->bass + 24, 0.14f, 0.5f, 0.8f);
        }
    }
}

bool music_catacombs_render(Music *out)
{
    static const BandRoom crypt = { { 1.5f, 0.9f, 0.45f, 0.035f, 0.034f, 160.0f }, 0.95f, { 0.085f, 0.28f, 1.0f } };
    return band_render(out, MUSIC_CATACOMBS_FRAMES, catacombs, &crypt);
}

bool music_witch_render(Music *out)
{
    static const BandRoom hall = { { 1.1f, 0.82f, 0.35f, 0.012f, 0.028f, 220.0f }, 0.55f, { 0.11f, 0.24f, 2.5f } };
    return band_render(out, MUSIC_WITCH_FRAMES, witch, &hall);
}
