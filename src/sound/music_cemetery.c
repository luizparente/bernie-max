/*
 * music_cemetery.[ch] - The Cold Cemetery and the last fight (see music_cemetery.h).
 */
#include "sound/music_cemetery.h"

#include "sound/music_finale_band.h"

#define RATE ((float)MUSIC_RATE)

typedef struct Chord {
    uint8_t bass, tone[3];
} Chord;

/* ---- Cold Cemetery ---- */

static const Chord k_cold[8] = {
    { 35, { 54, 59, 62 } }, { 31, { 55, 59, 62 } }, { 40, { 52, 55, 59 } }, { 42, { 54, 58, 61 } },
    { 35, { 54, 59, 62 } }, { 33, { 52, 57, 61 } }, { 31, { 55, 59, 62 } }, { 42, { 54, 58, 61 } },
};

static const int8_t k_box[8][8] = {
    { 78, -1, -1, -1, 74, -1, 71, -1 }, { 74, -1, -1, -1, -1, -1, 0, 0 }, { 76, -1, 79, -1, 78, -1, 76, -1 }, { 73, -1, -1, -1, 70, -1, -1, -1 },
    { 78, -1, -1, -1, 83, -1, 81, -1 }, { 81, -1, 76, -1, -1, -1, 0, 0 }, { 79, -1, 78, -1, 74, -1, 71, -1 }, { 73, -1, -1, -1, -1, -1, 0, 0 },
};

static void cemetery(Mix *mix, Band *band)
{
    const long beat = (long)MUSIC_RATE * 60 / MUSIC_CEMETERY_BPM, bar = beat * 4;
    for (int b = 0; b < MUSIC_CEMETERY_BARS; b++) {
        const Chord *c = &k_cold[b % 8];
        const long start = (long)b * bar;
        for (int k = 0; k < 3; k++) {
            mix_pad_note(mix, start, c->tone[k], 0.055f, 0.18f, 0.9f, (int)bar, (int)(0.6f * RATE));
        }
        mix_pad_note(mix, start, c->tone[0] + 24, 0.016f, 0.85f, 1.0f, (int)bar, (int)(1.2f * RATE));      /* the wind in the branches */
        band_play(mix, band, BAND_BASS, start, c->bass, 0.4f, 0.0f, 0.3f);
        band_play(mix, band, BAND_BASS, start + 2 * beat, c->bass + 7, 0.2f, 0.0f, 0.3f);
        for (int s = 0; s < 8; s++) {
            const int tune = k_box[b % 8][s];
            if (tune > 0) {
                band_play(mix, band, BAND_CELESTA, start + (long)s * beat / 2, tune, 0.42f, 0.15f, 0.85f);
            }
            if (b >= 8 && s % 2 == 1) {
                band_play(mix, band, BAND_HARP, start + (long)s * beat / 2, c->tone[(s / 2) % 3] + 12, 0.14f, -0.5f, 0.7f);
            }
        }
        if (b % 4 == 3) {
            band_play(mix, band, BAND_BELL, start + 3 * beat, c->bass + 24, 0.22f, -0.35f, 1.0f);
        }
    }
}

/* ---- The Last Stand ---- */

static const Chord k_stand[8] = {
    { 36, { 55, 60, 63 } }, { 32, { 56, 60, 63 } }, { 34, { 53, 58, 62 } }, { 31, { 55, 59, 62 } },
    { 41, { 53, 56, 60 } }, { 36, { 55, 60, 63 } }, { 38, { 53, 56, 62 } }, { 31, { 55, 59, 62 } },
};

static const int8_t k_brave[8][8] = {
    { 72, -1, 75, 72, 79, -1, -1, -1 }, { 80, -1, 79, 75, 72, -1, 75, -1 }, { 77, -1, 74, 70, 77, -1, 82, -1 }, { 79, -1, -1, 0, 74, 75, 74, 71 },
    { 77, -1, 80, -1, 84, -1, 80, -1 }, { 79, -1, 75, -1, 72, 75, 79, -1 }, { 80, -1, 77, -1, 74, -1, 77, -1 }, { 79, 0, 79, 0, 83, -1, 86, -1 },
};

static void showdown(Mix *mix, Band *band)
{
    const long beat = (long)MUSIC_RATE * 60 / MUSIC_SHOWDOWN_BPM, bar = beat * 4;
    for (int b = 0; b < MUSIC_SHOWDOWN_BARS; b++) {
        const Chord *c = &k_stand[b % 8];
        const long start = (long)b * bar;
        const bool high = b >= MUSIC_SHOWDOWN_BARS / 2;
        for (int k = 0; k < 3; k++) {
            mix_pad_note(mix, start, c->tone[k], 0.05f, 0.4f, 0.7f, (int)bar, (int)(0.1f * RATE));
            if (high) {
                mix_pad_note(mix, start, c->tone[k] + 12, 0.022f, 0.6f, 0.8f, (int)bar, (int)(0.1f * RATE));
            }
        }
        for (int bt = 0; bt < 4; bt++) {                                                        /* the gallop: long, short, short */
            const long at = start + (long)bt * beat;
            band_play(mix, band, BAND_BASS, at, c->bass, 0.44f, 0.0f, 0.1f);
            band_play(mix, band, BAND_BASS, at + beat / 2, c->bass + 12, 0.26f, 0.0f, 0.1f);
            band_play(mix, band, BAND_BASS, at + 3 * beat / 4, c->bass + 12, 0.26f, 0.0f, 0.1f);
            mix_place(mix, at, &band->timpani, bt == 0 ? 0.46f : 0.24f, bt % 2 ? 0.25f : -0.25f, 0.3f);
            if (bt % 2 == 1) {
                mix_place(mix, at, &band->brush, 0.34f, 0.0f, 0.3f);
            }
        }
        for (int s = 0; s < 8; s++) {
            const long at = start + (long)s * beat / 2;
            const int tune = k_brave[b % 8][s];
            if (tune > 0) {
                band_play(mix, band, BAND_HARP, at, tune, 0.46f, 0.1f, 0.4f);
                band_play(mix, band, BAND_CELESTA, at, tune - 12, 0.22f, -0.2f, 0.4f);
                if (high) {
                    band_play(mix, band, BAND_CELESTA, at, tune + 12, 0.15f, 0.4f, 0.6f);
                }
            }
        }
        if (b % 8 == 7) {
            for (int s = 0; s < 8; s++) {
                mix_place(mix, start + 2 * beat + (long)s * beat / 4, &band->timpani, 0.16f + 0.045f * (float)s, 0.0f, 0.4f);
            }
        }
        if (b % 8 == 0) {
            band_play(mix, band, BAND_BELL, start, c->bass + 24, 0.2f, 0.0f, 0.9f);
        }
    }
}

bool music_cemetery_render(Music *out)
{
    static const BandRoom night = { { 1.5f, 0.89f, 0.4f, 0.03f, 0.034f, 180.0f }, 0.9f, { 0.09f, 0.27f, 2.0f } };
    return band_render(out, MUSIC_CEMETERY_FRAMES, cemetery, &night);
}

bool music_showdown_render(Music *out)
{
    static const BandRoom arena = { { 1.2f, 0.83f, 0.35f, 0.015f, 0.028f, 200.0f }, 0.55f, { 0.115f, 0.24f, 2.5f } };
    return band_render(out, MUSIC_SHOWDOWN_FRAMES, showdown, &arena);
}
