#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "sound/music.h"
#include "test.h"

#define BAR_FRAMES (MUSIC_SAMPLES_PER_BEAT * MUSIC_BEATS_PER_BAR)

/* The whole soundtrack takes a second to render: do it once for every test. */
static Music *soundtrack(void)
{
    static Music music;
    static bool rendered;
    if (!rendered) {
        rendered = true;
        CHECK(music_render(&music));
    }
    return &music;
}

static float sample_at(const Music *music, int frame, int channel)
{
    const int wrapped = ((frame % music->frames) + music->frames) % music->frames;
    return (float)music->data[2 * wrapped + channel] / 32768.0f;
}

/* Loudness of `count` frames from `from` (wrapping), in dB below full scale. */
static double level_db(const Music *music, int from, int count)
{
    double sum = 0.0;
    for (int i = 0; i < count; i++) {
        for (int c = 0; c < 2; c++) {
            const double v = (double)sample_at(music, from + i, c);
            sum += v * v;
        }
    }
    return 10.0 * log10(sum / (2.0 * (double)count) + 1e-12);
}

/* Energy of a pitch class (0 = C .. 11 = B) over a stretch, from 80 Hz to 3 kHz,
 * by a Goertzel filter at each octave's frequency. */
static double pitch_class_energy(const Music *music, int from, int count, int pitch_class)
{
    double total = 0.0;
    for (int midi = 36 + pitch_class; midi < 100; midi += 12) {
        const double freq = 440.0 * pow(2.0, ((double)midi - 69.0) / 12.0);
        if (freq < 80.0 || freq > 3000.0) {
            continue;
        }
        const double w = 2.0 * 3.14159265358979 * freq / (double)MUSIC_RATE;
        const double coeff = 2.0 * cos(w);
        double s1 = 0.0;
        double s2 = 0.0;
        for (int i = 0; i < count; i++) {
            const double window = 0.5 - 0.5 * cos(2.0 * 3.14159265358979 * (double)i / (double)count);
            const double s = (double)sample_at(music, from + i, 0) * window + coeff * s1 - s2;
            s2 = s1;
            s1 = s;
        }
        total += s1 * s1 + s2 * s2 - coeff * s1 * s2;
    }
    return total;
}

static void test_it_is_exactly_one_minute_of_stereo(void)
{
    const Music *music = soundtrack();
    CHECK(music->data != NULL);
    CHECK(music->frames == MUSIC_FRAMES);
    CHECK(music->frames == 60 * MUSIC_RATE);
    CHECK(MUSIC_SAMPLES_PER_BEAT * MUSIC_BEATS_PER_BAR * MUSIC_BARS == music->frames);
}

static void test_the_level_is_healthy_and_never_clips(void)
{
    const Music *music = soundtrack();
    int peak = 0;
    double sum_l = 0.0;
    double sum_r = 0.0;
    for (int i = 0; i < music->frames; i++) {
        peak = abs(music->data[2 * i]) > peak ? abs(music->data[2 * i]) : peak;
        peak = abs(music->data[2 * i + 1]) > peak ? abs(music->data[2 * i + 1]) : peak;
        sum_l += (double)music->data[2 * i];
        sum_r += (double)music->data[2 * i + 1];
    }
    CHECK(peak > 12000);                    /* not timid */
    CHECK(peak < 31000);                    /* headroom: the limiter keeps it clean */
    const double rms = level_db(music, 0, music->frames);
    CHECK(rms > -26.0 && rms < -15.0);
    CHECK(fabs(sum_l / (double)music->frames) < 40.0);      /* no DC offset */
    CHECK(fabs(sum_r / (double)music->frames) < 40.0);
}

static void test_it_is_the_same_every_time(void)
{
    Music again;
    const Music *music = soundtrack();
    CHECK(music_render(&again));
    CHECK(again.frames == music->frames);
    CHECK(memcmp(again.data, music->data, (size_t)music->frames * 2 * sizeof *music->data) == 0);
    music_free(&again);
    CHECK(again.data == NULL && again.frames == 0);
}

static void test_the_loop_has_no_seam_in_the_waveform(void)
{
    const Music *music = soundtrack();
    for (int c = 0; c < 2; c++) {
        /* The step across the join is no bigger than steps all around it. */
        float local = 0.0f;
        for (int i = -2000; i < 2000; i++) {
            if (i == 0) {
                continue;
            }
            local = fmaxf(local, fabsf(sample_at(music, i, c) - sample_at(music, i - 1, c)));
        }
        const float seam = fabsf(sample_at(music, 0, c) - sample_at(music, -1, c));
        CHECK(seam <= local);
    }
}

static void test_the_join_is_an_ordinary_bar_line_in_loudness(void)
{
    const Music *music = soundtrack();
    const int window = MUSIC_RATE / 10;
    double others = 0.0;
    for (int bar = 1; bar < MUSIC_BARS; bar++) {
        const int at = bar * BAR_FRAMES;
        others = fmax(others, fabs(level_db(music, at, window) - level_db(music, at - window, window)));
    }
    const double seam = fabs(level_db(music, 0, window) - level_db(music, -window, window));
    CHECK(seam <= others);          /* no bigger a step than the bar lines it is like */

    /* The first and last bars sit at the same level, so nothing swells or dips. */
    CHECK_NEAR(level_db(music, 0, BAR_FRAMES),
               level_db(music, (MUSIC_BARS - 1) * BAR_FRAMES, BAR_FRAMES), 2.0);
}

/* A layer made of circular noise is the hard case for a seam: check it alone. */
static void test_the_wind_alone_joins_without_a_seam(void)
{
    Music wind;
    CHECK(music_render_layers(MUSIC_LAYER_WIND, &wind));
    for (int c = 0; c < 2; c++) {
        float local = 0.0f;
        for (int i = -3000; i < 3000; i++) {
            if (i != 0) {
                local = fmaxf(local, fabsf(sample_at(&wind, i, c) - sample_at(&wind, i - 1, c)));
            }
        }
        CHECK(fabsf(sample_at(&wind, 0, c) - sample_at(&wind, -1, c)) <= local);
    }
    CHECK(level_db(&wind, 0, wind.frames) > -40.0);         /* it is there */
    music_free(&wind);
}

static void test_a_note_ringing_over_the_end_is_still_ringing_at_the_start(void)
{
    /* Only the arpeggio: its last notes ring (and echo) into the first bar. */
    Music arp;
    CHECK(music_render_layers(MUSIC_LAYER_ARP, &arp));
    /* The first 40 ms hold the tail of the last bar: loud, not silent as a
     * render with no wrapping would leave it. */
    CHECK(level_db(&arp, 0, MUSIC_RATE / 25) > level_db(&arp, 0, arp.frames) - 12.0);
    music_free(&arp);
}

static void test_the_harmony_is_the_one_written(void)
{
    const Music *music = soundtrack();
    enum { C, CS, D, DS, E, F, FS, G, GS, A, AS, B };
    const int bar7 = 6 * BAR_FRAMES;       /* B7: D# natural, never D */
    CHECK(pitch_class_energy(music, bar7, BAR_FRAMES, DS) >
          3.0 * pitch_class_energy(music, bar7, BAR_FRAMES, D));
    const int bar1 = 0;                     /* E minor: G natural, not G# */
    CHECK(pitch_class_energy(music, bar1, BAR_FRAMES, G) >
          3.0 * pitch_class_energy(music, bar1, BAR_FRAMES, GS));
    CHECK(pitch_class_energy(music, bar1, BAR_FRAMES, E) >
          3.0 * pitch_class_energy(music, bar1, BAR_FRAMES, F));
    const int bar24 = 23 * BAR_FRAMES;      /* B7 again: it leads back to bar 1 */
    CHECK(pitch_class_energy(music, bar24, BAR_FRAMES, B) >
          3.0 * pitch_class_energy(music, bar24, BAR_FRAMES, AS));
    CHECK(pitch_class_energy(music, bar24, BAR_FRAMES, DS) >
          3.0 * pitch_class_energy(music, bar24, BAR_FRAMES, D));
    (void)C; (void)CS; (void)FS;
}

static void test_the_lift_is_bigger_than_the_frost(void)
{
    const Music *music = soundtrack();
    /* The choir, cello and drum come in for bars 9-16: it swells, and it is not
     * a fixed loudness all the way through. */
    const double frost = level_db(music, 0, 8 * BAR_FRAMES);
    const double lift = level_db(music, 8 * BAR_FRAMES, 8 * BAR_FRAMES);
    const double hush = level_db(music, 16 * BAR_FRAMES, 8 * BAR_FRAMES);
    CHECK(lift > frost + 1.0);
    CHECK(lift > hush + 1.0);
}

static void test_each_layer_adds_something(void)
{
    static const unsigned layers[] = {
        MUSIC_LAYER_PAD, MUSIC_LAYER_BASS, MUSIC_LAYER_ARP, MUSIC_LAYER_MELODY,
        MUSIC_LAYER_LEAD, MUSIC_LAYER_CHOIR, MUSIC_LAYER_CELLO,
        MUSIC_LAYER_PERCUSSION, MUSIC_LAYER_SPARKLE
    };
    for (size_t i = 0; i < sizeof layers / sizeof layers[0]; i++) {
        Music stem;
        CHECK(music_render_layers(layers[i], &stem));
        CHECK(level_db(&stem, 0, stem.frames) > -40.0);     /* it is not silent */
        music_free(&stem);
    }
    Music nothing;
    CHECK(music_render_layers(0, &nothing));                /* an empty mask: silence */
    CHECK(level_db(&nothing, 0, nothing.frames) < -80.0);
    music_free(&nothing);
}

void test_music(void)
{
    test_it_is_exactly_one_minute_of_stereo();
    test_the_level_is_healthy_and_never_clips();
    test_it_is_the_same_every_time();
    test_the_loop_has_no_seam_in_the_waveform();
    test_the_join_is_an_ordinary_bar_line_in_loudness();
    test_the_wind_alone_joins_without_a_seam();
    test_a_note_ringing_over_the_end_is_still_ringing_at_the_start();
    test_the_harmony_is_the_one_written();
    test_the_lift_is_bigger_than_the_frost();
    test_each_layer_adds_something();
    music_free(soundtrack());
}
