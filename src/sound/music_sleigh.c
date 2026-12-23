/*
 * music_sleigh.[ch] - The ride home and the last words (see music_sleigh.h).
 */
#include "sound/music_sleigh.h"

#include "sound/music_finale_band.h"

#define RATE ((float)MUSIC_RATE)

typedef struct Chord {
    uint8_t bass, tone[3];
} Chord;

/* ---- Sleigh Ride Home ---- */

static const Chord k_ride[8] = {
    { 41, { 57, 60, 65 } }, { 41, { 57, 60, 65 } }, { 46, { 58, 62, 65 } }, { 36, { 55, 58, 64 } },
    { 41, { 57, 60, 65 } }, { 38, { 57, 62, 65 } }, { 43, { 55, 58, 62 } }, { 36, { 55, 60, 64 } },
};

static const int8_t k_skip[16][8] = {
    { 81, 0, 81, 0, 81, -1, 77, 0 }, { 84, -1, 81, 0, 77, -1, 0, 0 }, { 82, 0, 82, 0, 86, -1, 82, 0 }, { 84, -1, -1, 0, 79, 81, 82, 84 },
    { 81, 0, 81, 0, 81, -1, 84, 0 }, { 86, -1, 89, 0, 86, -1, 81, 0 }, { 82, 0, 81, 0, 79, 0, 77, 0 }, { 79, -1, -1, 0, 76, -1, 79, -1 },
    { 77, -1, 81, -1, 84, -1, 89, -1 }, { 88, 0, 86, 0, 84, -1, -1, 0 }, { 86, -1, 82, -1, 77, -1, 82, -1 }, { 84, 0, 82, 0, 79, -1, 76, -1 },
    { 77, -1, 81, -1, 84, -1, 89, -1 }, { 89, 0, 93, 0, 89, -1, 86, 0 }, { 82, 0, 86, 0, 84, 0, 79, 0 }, { 77, -1, -1, -1, 89, -1, 0, 0 },
};

static void ride(Mix *mix, Band *band)
{
    const long beat = (long)MUSIC_RATE * 60 / MUSIC_SLEIGH_BPM, bar = beat * 4;
    for (int b = 0; b < MUSIC_SLEIGH_BARS; b++) {
        const Chord *c = &k_ride[b % 8];
        const long start = (long)b * bar;
        for (int k = 0; k < 3; k++) {
            mix_pad_note(mix, start, c->tone[k], 0.04f, 0.45f, 0.6f, (int)bar, (int)(0.12f * RATE));
        }
        for (int s = 0; s < 8; s++) {
            const long at = start + (long)s * beat / 2;
            mix_place(mix, at, &band->shake, s % 2 == 0 ? 0.3f : 0.17f, s % 2 == 0 ? -0.3f : 0.3f, 0.3f);       /* the sleigh bells */
            band_play(mix, band, BAND_BELL, at, c->tone[2] + 36, s % 2 == 0 ? 0.018f : 0.01f, -0.4f, 0.4f);
            const int tune = k_skip[b % 16][s];
            if (tune > 0) {
                band_play(mix, band, BAND_CELESTA, at, tune, 0.46f, 0.12f, 0.5f);
                if (b >= 16) {
                    band_play(mix, band, BAND_HARP, at, tune - 12, 0.22f, -0.2f, 0.4f);
                }
            }
        }
        for (int bt = 0; bt < 4; bt++) {
            const long at = start + (long)bt * beat;
            if (bt % 2 == 0) {
                band_play(mix, band, BAND_BASS, at, c->bass + (bt == 2 ? 7 : 0), 0.46f, 0.0f, 0.15f);       /* oom... */
            } else {
                for (int k = 0; k < 3; k++) {
                    band_play(mix, band, BAND_HARP, at + k * 60, c->tone[k], 0.14f, -0.4f + 0.4f * (float)k, 0.3f);    /* ...pah */
                }
                mix_place(mix, at, &band->brush, 0.2f, 0.2f, 0.3f);
            }
        }
        if (b % 4 == 3) {
            band_play(mix, band, BAND_BELL, start + 2 * beat, c->tone[0] + 24, 0.16f, 0.6f, 0.8f);
        }
    }
}

/* ---- To My Dear Ones ---- */

static const Chord k_dear[8] = {
    { 36, { 55, 60, 64 } }, { 33, { 57, 60, 64 } }, { 41, { 57, 60, 65 } }, { 43, { 55, 59, 62 } },
    { 40, { 55, 59, 64 } }, { 33, { 57, 60, 64 } }, { 38, { 57, 62, 65 } }, { 43, { 55, 59, 62 } },
};

static const int8_t k_lullaby[16][4] = {
    { 76, -1, 79, -1 }, { 84, -1, -1, 83 }, { 81, -1, 77, -1 }, { 79, -1, -1, -1 }, { 79, -1, 83, -1 }, { 81, -1, 76, -1 }, { 77, -1, 81, 79 }, { 74, -1, -1, -1 },
    { 76, -1, 79, -1 }, { 84, -1, -1, 86 }, { 89, -1, 88, 86 }, { 86, -1, -1, -1 }, { 88, -1, 83, -1 }, { 84, -1, 81, -1 }, { 77, -1, 79, 74 }, { 72, -1, -1, -1 },
};

static void dear(Mix *mix, Band *band)
{
    const long beat = (long)MUSIC_RATE * 60 / MUSIC_THE_END_BPM, bar = beat * 4;
    for (int b = 0; b < MUSIC_THE_END_BARS; b++) {
        const Chord *c = &k_dear[b % 8];
        const long start = (long)b * bar;
        for (int k = 0; k < 3; k++) {
            mix_pad_note(mix, start, c->tone[k], 0.058f, 0.26f, 0.9f, (int)bar, (int)(0.6f * RATE));
        }
        band_play(mix, band, BAND_BASS, start, c->bass, 0.36f, 0.0f, 0.3f);
        for (int s = 0; s < 8; s++) {                                                                /* the harp rocks up and down */
            static const int k_rock[8] = { 0, 1, 2, 1, 0, 1, 2, 1 };
            band_play(mix, band, BAND_HARP, start + (long)s * beat / 2, c->tone[k_rock[s]] + (s >= 4 ? 12 : 0), 0.15f, -0.35f, 0.7f);
        }
        for (int bt = 0; bt < 4; bt++) {
            const int tune = k_lullaby[b][bt];
            if (tune > 0) {
                band_play(mix, band, BAND_CELESTA, start + (long)bt * beat, tune, 0.44f, 0.15f, 0.8f);
            }
        }
        if (b % 8 == 0) {
            band_play(mix, band, BAND_BELL, start, c->tone[0] + 24, 0.14f, 0.4f, 1.0f);
        }
    }
}

bool music_sleigh_render(Music *out)
{
    static const BandRoom sky = { { 1.2f, 0.84f, 0.25f, 0.015f, 0.03f, 220.0f }, 0.65f, { 0.11f, 0.25f, 3.0f } };
    return band_render(out, MUSIC_SLEIGH_FRAMES, ride, &sky);
}

bool music_the_end_render(Music *out)
{
    static const BandRoom hearth = { { 1.35f, 0.88f, 0.35f, 0.02f, 0.032f, 180.0f }, 0.8f, { 0.09f, 0.28f, 2.0f } };
    return band_render(out, MUSIC_THE_END_FRAMES, dear, &hearth);
}
