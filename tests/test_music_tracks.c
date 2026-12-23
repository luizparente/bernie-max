/*
 * test_music_tracks.c - The four soundtracks (sound/music_tracks.h): each the right length and level, seamless, the
 * same every time, and in the key it is written in (the house has no minor third: the user asked for nothing sad;
 * the cave keeps the flat second and the flat fifth that make it dark), and the choice of which plays where.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "sound/music_cemetery.h"
#include "sound/music_crypt.h"
#include "sound/music_sleigh.h"
#include "core/config.h"
#include "core/tuning.h"
#include "sound/music_cave.h"
#include "sound/music_fort.h"
#include "sound/music_house.h"
#include "sound/music_map.h"
#include "sound/music_falls.h"
#include "sound/music_clocktower.h"
#include "sound/music_hotsprings.h"
#include "sound/music_halls.h"
#include "sound/music_lake.h"
#include "sound/music_sky.h"
#include "sound/music_village.h"
#include "sound/music_boiler.h"
#include "sound/music_foundry.h"
#include "sound/music_mine_score.h"
#include "sound/music_pass_score.h"
#include "sound/music_slide.h"
#include "world/game_fort_music.h"
#include "sound/music_stables.h"
#include "sound/music_stables_score.h"
#include "sound/music_stables_tense.h"
#include "world/game_stables_music.h"
#include "world/game_slide_music.h"
#include "sound/music_workshop.h"
#include "sound/music_wreck.h"
#include "sound/music_wreck_guns.h"
#include "sound/music_wreck_score.h"
#include "sound/music_tracks.h"
#include "world/game.h"
#include "world/house.h"
#include "world/stage.h"
#include "test.h"

/* A soundtrack takes a second to render: once for every test. */
static const Music *soundtrack(MusicTrack track)
{
    static Music music[MUSIC_TRACK_COUNT];
    static bool rendered[MUSIC_TRACK_COUNT];
    if (!rendered[track]) {
        rendered[track] = true;
        CHECK(music_track_render(track, &music[track]));
    }
    return &music[track];
}

static float sample_at(const Music *music, int frame, int channel)
{
    const int wrapped = ((frame % music->frames) + music->frames) % music->frames;
    return (float)music->data[2 * wrapped + channel] / 32768.0f;
}

static const int k_frames[MUSIC_TRACK_COUNT] = {
    [MUSIC_TRACK_WINTER] = MUSIC_FRAMES,
    [MUSIC_TRACK_MAP] = MUSIC_MAP_FRAMES,
    [MUSIC_TRACK_HOUSE] = MUSIC_HOUSE_FRAMES,
    [MUSIC_TRACK_CAVE] = MUSIC_CAVE_FRAMES,
    [MUSIC_TRACK_LAKE] = MUSIC_LAKE_FRAMES,
    [MUSIC_TRACK_SKY] = MUSIC_SKY_FRAMES,
    [MUSIC_TRACK_VILLAGE] = MUSIC_VILLAGE_FRAMES,
    [MUSIC_TRACK_FOUNDRY] = MUSIC_FOUNDRY_FRAMES,
    [MUSIC_TRACK_WORKSHOP] = MUSIC_WORKSHOP_FRAMES,
    [MUSIC_TRACK_BOILER] = MUSIC_BOILER_FRAMES,
    [MUSIC_TRACK_PASS] = MUSIC_PASS_FRAMES,
    [MUSIC_TRACK_PASS_ROLL] = MUSIC_PASS_FRAMES,
    [MUSIC_TRACK_SLIDE] = MUSIC_SLIDE_FRAMES,
    [MUSIC_TRACK_SLIDE_STEEP] = MUSIC_SLIDE_FRAMES,
    [MUSIC_TRACK_SLIDE_AVALANCHE] = MUSIC_SLIDE_FRAMES,
    [MUSIC_TRACK_WRECK] = MUSIC_WRECK_FRAMES,
    [MUSIC_TRACK_WRECK_GUNS] = MUSIC_WRECK_FRAMES,
    [MUSIC_TRACK_MINE] = MUSIC_MINE_FRAMES,
    [MUSIC_TRACK_MINE_RAIL] = MUSIC_MINE_FRAMES,
    [MUSIC_TRACK_MINE_WARM] = MUSIC_MINE_FRAMES,
    [MUSIC_TRACK_FORT] = MUSIC_FORT_FRAMES,
    [MUSIC_TRACK_FORT_TENSE] = MUSIC_FORT_FRAMES,
    [MUSIC_TRACK_FORT_FANFARE] = MUSIC_FORT_FRAMES,
    [MUSIC_TRACK_STABLES] = MUSIC_STABLES_FRAMES,
    [MUSIC_TRACK_STABLES_TENSE] = MUSIC_STABLES_FRAMES,
    [MUSIC_TRACK_FALLS] = MUSIC_FALLS_FRAMES,
    [MUSIC_TRACK_FALLS_RAPIDS] = MUSIC_FALLS_RAPIDS_FRAMES,
    [MUSIC_TRACK_CLOCKTOWER] = MUSIC_CLOCKTOWER_FRAMES,
    [MUSIC_TRACK_CLOCKTOWER_BELL] = MUSIC_CLOCKTOWER_BELL_FRAMES,
    [MUSIC_TRACK_HOTSPRINGS] = MUSIC_HOTSPRINGS_FRAMES,
    [MUSIC_TRACK_HOTSPRINGS_BOIL] = MUSIC_HOTSPRINGS_BOIL_FRAMES,
    [MUSIC_TRACK_HALLS] = MUSIC_HALLS_FRAMES,
    [MUSIC_TRACK_THRONE] = MUSIC_THRONE_FRAMES,
    [MUSIC_TRACK_CATACOMBS] = MUSIC_CATACOMBS_FRAMES,
    [MUSIC_TRACK_WITCH] = MUSIC_WITCH_FRAMES,
    [MUSIC_TRACK_CEMETERY] = MUSIC_CEMETERY_FRAMES,
    [MUSIC_TRACK_SHOWDOWN] = MUSIC_SHOWDOWN_FRAMES,
    [MUSIC_TRACK_SLEIGH] = MUSIC_SLEIGH_FRAMES,
    [MUSIC_TRACK_THE_END] = MUSIC_THE_END_FRAMES
};

static void test_every_loop_is_a_whole_number_of_bars(void)
{
    CHECK(MUSIC_MAP_FRAMES == MUSIC_RATE * 60 / MUSIC_MAP_BPM * MUSIC_MAP_BEATS_PER_BAR * MUSIC_MAP_BARS);
    CHECK(MUSIC_HOUSE_FRAMES == 48 * MUSIC_RATE);           /* 16 bars at 80 BPM */
    CHECK(MUSIC_MAP_FRAMES == 2540160);                     /* 24 bars at 100 BPM: 57.6 s */
    CHECK(MUSIC_CAVE_FRAMES == 2540160);                    /* 12 bars at 50 BPM: 57.6 s */
    CHECK(MUSIC_LAKE_FRAMES == 1512000);                    /* 16 bars at 112 BPM: 34.3 s */
    CHECK(MUSIC_SKY_FRAMES == 1209600);                     /* 16 bars at 140 BPM: 27.4 s */
    CHECK(MUSIC_VILLAGE_FRAMES == 1411200);                 /* 16 bars at 120 BPM: 32 s */
    CHECK(MUSIC_FOUNDRY_FRAMES == 1881600);                 /* 16 bars at 90 BPM: 42.7 s */
    CHECK(MUSIC_WORKSHOP_FRAMES == 1344000);                /* 16 bars at 126 BPM: 30.5 s */
    CHECK(MUSIC_BOILER_FRAMES == 1209600);                  /* 16 bars at 140 BPM: 27.4 s */
    CHECK(MUSIC_PASS_FRAMES == 2352000);                    /* 12 bars at 54 BPM: 53.3 s */
    CHECK(MUSIC_SLIDE_FRAMES == 1128960);                   /* 16 bars at 150 BPM: 25.6 s */
    CHECK(MUSIC_FORT_FRAMES == 1411200);                    /* 16 bars at 120 BPM: 32 s */
    CHECK(MUSIC_WRECK_FRAMES == 1568000);                   /* 16 bars of 6/8 at 54 BPM: 35.6 s */
    CHECK(MUSIC_STABLES_FRAMES == 1568000);                 /* 16 bars of 4/4 at 108 BPM: 35.6 s */
    CHECK(MUSIC_FALLS_FRAMES == 1411200);                   /* 16 bars at 120 BPM: 32 s */
    CHECK(MUSIC_FALLS_RAPIDS_FRAMES == 1128960);            /* 16 bars at 150 BPM: 25.6 s */
    CHECK(MUSIC_CLOCKTOWER_FRAMES == 1323000);              /* 24 bars of 3/4 at 144 BPM: 30 s */
    CHECK(MUSIC_CLOCKTOWER_BELL_FRAMES == 1058400);         /* the same at 180 BPM: 24 s */
    CHECK(MUSIC_HOTSPRINGS_FRAMES == 1512000);              /* 16 bars at 112 BPM: 34.3 s */
    CHECK(MUSIC_HOTSPRINGS_BOIL_FRAMES == 1209600);         /* 16 bars at 140 BPM: 27.4 s */
    CHECK(MUSIC_HALLS_FRAMES == 1764000);                   /* 32 bars of 3/4 at 144 BPM: 40 s */
    CHECK(MUSIC_THRONE_FRAMES == 1693440);                  /* 32 bars of 3/4 at 150 BPM: 38.4 s */
    for (int t = 0; t < MUSIC_TRACK_COUNT; t++) {
        const Music *music = soundtrack((MusicTrack)t);
        CHECK(music->data != NULL);
        CHECK(music->frames == k_frames[t]);
    }
}

static void test_every_loop_is_healthy_and_never_clips(void)
{
    for (int t = 0; t < MUSIC_TRACK_COUNT; t++) {
        const Music *music = soundtrack((MusicTrack)t);
        int peak = 0;
        double sum = 0.0;
        double mean = 0.0;
        for (int i = 0; i < music->frames * 2; i++) {
            const int v = abs(music->data[i]);
            peak = v > peak ? v : peak;
            sum += (double)music->data[i] * (double)music->data[i];
            mean += (double)music->data[i];
        }
        const double rms_db = 10.0 * log10(sum / (2.0 * (double)music->frames) / (32768.0 * 32768.0));
        CHECK(peak < 32767);                                /* the limiter holds */
        CHECK(peak > 8000);                                 /* and it is not whispering */
        CHECK(rms_db > -24.0 && rms_db < -16.0);            /* about as loud as the others */
        CHECK(fabs(mean / (2.0 * (double)music->frames)) < 50.0);       /* no DC */
    }
}

/* Every loop opens with its full weight: the user found the cave's slow to begin (a drone with nothing over it). */
static void test_every_loop_starts_at_once(void)
{
    for (int t = 0; t < MUSIC_TRACK_COUNT; t++) {
        const Music *music = soundtrack((MusicTrack)t);
        const int opening = 2 * MUSIC_RATE;
        double all = 0.0;
        double first = 0.0;
        for (int i = 0; i < music->frames * 2; i++) {
            const double sq = (double)music->data[i] * (double)music->data[i];
            all += sq;
            first += i < opening * 2 ? sq : 0.0;
        }
        const double all_db = 10.0 * log10(all / (2.0 * (double)music->frames));
        const double first_db = 10.0 * log10(first / (2.0 * (double)opening));
        CHECK(first_db > all_db - 2.5);                     /* the first two seconds are as present as the whole loop */
    }
}

static void test_every_loop_joins_without_a_click(void)
{
    for (int t = 0; t < MUSIC_TRACK_COUNT; t++) {
        const Music *music = soundtrack((MusicTrack)t);
        double steps = 0.0;
        for (int i = 1; i < music->frames; i += 7) {
            steps += fabs((double)sample_at(music, i, 0) - (double)sample_at(music, i - 1, 0));
        }
        const double typical = steps / ((double)music->frames / 7.0);
        const double seam = fabs((double)sample_at(music, 0, 0) - (double)sample_at(music, -1, 0));
        const double seam_right = fabs((double)sample_at(music, 0, 1) - (double)sample_at(music, -1, 1));
        CHECK(seam < 8.0 * typical + 0.004);                /* the last frame leads into the first as any two do */
        CHECK(seam_right < 8.0 * typical + 0.004);
    }
}

static void test_a_loop_is_the_same_every_time(void)
{
    for (int t = 0; t < MUSIC_TRACK_COUNT; t++) {
        Music again;
        CHECK(music_track_render((MusicTrack)t, &again));
        const Music *music = soundtrack((MusicTrack)t);
        CHECK(again.frames == music->frames);
        CHECK(memcmp(again.data, music->data, (size_t)music->frames * 2 * sizeof *music->data) == 0);
        music_free(&again);
    }
}

/* Share of the energy (80 Hz to 3 kHz, summed over the octaves) that is pitch class `pc` (0 = C), by Goertzel at
 * the exact pitches: long held notes weigh most, so ask "is it there?" and "is the wrong one absent?", not for a mix. */
static double pitch_share(const Music *music, int pc)
{
    double total[12] = { 0 };
    const int stride = 4;                                   /* every 4th frame: still 11 kHz, plenty */
    const int count = music->frames / stride;
    for (int cls = 0; cls < 12; cls++) {
        for (int midi = 36 + cls; midi < 100; midi += 12) {
            const double freq = 440.0 * pow(2.0, ((double)midi - 69.0) / 12.0);
            if (freq < 80.0 || freq > 3000.0) {
                continue;
            }
            const double w = 2.0 * 3.14159265358979 * freq * (double)stride / (double)MUSIC_RATE;
            const double coeff = 2.0 * cos(w);
            double s1 = 0.0;
            double s2 = 0.0;
            for (int i = 0; i < count; i++) {
                const double window = 0.5 - 0.5 * cos(2.0 * 3.14159265358979 * (double)i / (double)count);
                const double s = (double)sample_at(music, i * stride, 0) * window + coeff * s1 - s2;
                s2 = s1;
                s1 = s;
            }
            total[cls] += s1 * s1 + s2 * s2 - coeff * s1 * s2;
        }
    }
    double sum = 0.0;
    for (int cls = 0; cls < 12; cls++) {
        sum += total[cls];
    }
    return total[pc] / sum;
}

enum { C = 0, CS, D, EB, E, F, FS, G, AB, A, BB, B };

static void test_the_house_is_in_a_major_key_with_no_minor_third(void)
{
    const Music *house = soundtrack(MUSIC_TRACK_HOUSE);
    CHECK(pitch_share(house, G) > 0.2);                     /* G major: the tonic... */
    CHECK(pitch_share(house, B) > 0.02);                    /* ...its major third... */
    CHECK(pitch_share(house, D) > 0.02);                    /* ...and its fifth */
    CHECK(pitch_share(house, BB) < 0.01);                   /* never the minor third (B flat) */
    CHECK(pitch_share(house, EB) < 0.01);                   /* nor the flat sixth or the flat seventh's cousins */
    CHECK(pitch_share(house, AB) < 0.01);
    CHECK(pitch_share(house, CS) < 0.01);
}

static void test_the_map_is_in_d_major(void)
{
    const Music *map = soundtrack(MUSIC_TRACK_MAP);
    CHECK(pitch_share(map, D) > 0.03);
    CHECK(pitch_share(map, FS) > 0.05);                     /* the major third */
    CHECK(pitch_share(map, A) > 0.3);                       /* the fifth: the dominant everything leans on */
    CHECK(pitch_share(map, F) < 0.03);                      /* never the minor third */
    CHECK(pitch_share(map, C) < 0.03);
    CHECK(pitch_share(map, BB) < 0.03);
}

static void test_the_cave_is_dark(void)
{
    const Music *cave = soundtrack(MUSIC_TRACK_CAVE);
    CHECK(pitch_share(cave, D) > 0.1);                      /* the drone never leaves D */
    CHECK(pitch_share(cave, F) > 0.05);                     /* the minor third */
    CHECK(pitch_share(cave, EB) > 0.03);                    /* the flat second: the Phrygian shadow */
    CHECK(pitch_share(cave, AB) > 0.1);                     /* the flat fifth: the devil's interval over the D */
    CHECK(pitch_share(cave, FS) < 0.02);                    /* never the major third, never bright */
}

static void test_the_lake_is_bright_and_in_d_major(void)
{
    const Music *lake = soundtrack(MUSIC_TRACK_LAKE);
    /* (The D bass sits at 73 Hz, under the 80 Hz floor of the measure, so the G of its G chord weighs the most: ask for presence.) */
    CHECK(pitch_share(lake, D) > 0.02);                     /* D major: the tonic... */
    CHECK(pitch_share(lake, FS) > 0.02);                    /* ...its major third (never the minor one)... */
    CHECK(pitch_share(lake, A) > 0.03);                     /* ...the fifth... */
    CHECK(pitch_share(lake, CS) > 0.05);                    /* ...and the leading note of the A chords */
    CHECK(pitch_share(lake, F) < 0.01);
    CHECK(pitch_share(lake, C) < 0.01);
    CHECK(pitch_share(lake, EB) < 0.01);
    CHECK(MUSIC_LAKE_BPM > MUSIC_MAP_BPM);                  /* the liveliest of the loops */
}

static void test_the_village_is_jaunty_in_g_major_and_the_foundry_dark_in_f_sharp_minor(void)
{
    const Music *village = soundtrack(MUSIC_TRACK_VILLAGE);
    CHECK(pitch_share(village, G) > 0.02);                  /* G major: the tonic... */
    CHECK(pitch_share(village, B) > 0.02);                  /* ...its major third (never the minor one)... */
    CHECK(pitch_share(village, D) > 0.02);                  /* ...the fifth... */
    CHECK(pitch_share(village, FS) > 0.03);                 /* ...and the leading note of the D chords */
    CHECK(pitch_share(village, F) < 0.01);                  /* nothing outside the scale */
    CHECK(pitch_share(village, CS) < 0.01);
    CHECK(pitch_share(village, EB) < 0.01);
    CHECK(pitch_share(village, BB) < 0.01);
    CHECK(MUSIC_VILLAGE_BPM > MUSIC_MAP_BPM);               /* brisk: a sleigh ride */
    const Music *foundry = soundtrack(MUSIC_TRACK_FOUNDRY);
    /* F# natural minor (F# G# A B C# D E): the minor third A is the song, and nothing outside the scale. */
    CHECK(pitch_share(foundry, FS) > 0.3);                  /* the tonic: the heavy bass leans on it... */
    CHECK(pitch_share(foundry, A) > 0.02);                  /* ...the minor third (never the major one)... */
    CHECK(pitch_share(foundry, CS) > 0.03);                 /* ...the fifth... */
    CHECK(pitch_share(foundry, D) > 0.05);                  /* ...and the flat six and seven: the D and E chords */
    CHECK(pitch_share(foundry, E) > 0.05);
    CHECK(pitch_share(foundry, F) < 0.01);                  /* never out of the scale... */
    CHECK(pitch_share(foundry, G) < 0.01);
    CHECK(pitch_share(foundry, C) < 0.01);
    CHECK(pitch_share(foundry, EB) < 0.01);
    CHECK(pitch_share(foundry, BB) < 0.01);
    CHECK(MUSIC_FOUNDRY_BPM < MUSIC_VILLAGE_BPM);           /* heavier, slower than the street */
}

static void test_the_workshop_is_a_clockwork_carol_in_c_major_and_the_boiler_room_in_c_minor(void)
{
    const Music *carol = soundtrack(MUSIC_TRACK_WORKSHOP);
    CHECK(pitch_share(carol, C) > 0.03);                    /* C major: the tonic... */
    CHECK(pitch_share(carol, E) > 0.03);                    /* ...its major third (never the minor one)... */
    CHECK(pitch_share(carol, G) > 0.03);                    /* ...the fifth... */
    CHECK(pitch_share(carol, EB) < 0.01);                   /* nothing outside the scale */
    CHECK(pitch_share(carol, FS) < 0.01);
    CHECK(pitch_share(carol, AB) < 0.01);
    CHECK(pitch_share(carol, BB) < 0.01);
    CHECK(pitch_share(carol, CS) < 0.01);
    const Music *boiler = soundtrack(MUSIC_TRACK_BOILER);
    /* C natural minor (C D Eb F G Ab Bb): the minor third is the song and the major one, the sixth and the seventh never sound. */
    CHECK(pitch_share(boiler, C) > 0.02);                   /* (the overdriven chug turns every power chord's root into its fifth: G weighs the most) */
    CHECK(pitch_share(boiler, EB) > 0.005);
    CHECK(pitch_share(boiler, G) > 0.1);
    CHECK(pitch_share(boiler, AB) > 0.1);
    CHECK(pitch_share(boiler, BB) > 0.01);
    CHECK(pitch_share(boiler, E) < 0.01);
    CHECK(pitch_share(boiler, A) < 0.01);
    CHECK(pitch_share(boiler, B) < 0.01);
    CHECK(pitch_share(boiler, FS) < 0.01);
    CHECK(MUSIC_BOILER_BPM > MUSIC_WORKSHOP_BPM);           /* it speeds up into the boiler hall */
}

static void test_the_sky_is_rock_in_e_minor(void)
{
    const Music *sky = soundtrack(MUSIC_TRACK_SKY);
    /* E natural minor (E F# G A B C D): the minor third and the flat six and seven are the song; nothing outside the scale. */
    CHECK(pitch_share(sky, G) > 0.15);                      /* the minor third (and the G chord) */
    CHECK(pitch_share(sky, C) > 0.05);                      /* the flat six: the C chords */
    CHECK(pitch_share(sky, D) > 0.1);                       /* the flat seven: the D chords */
    CHECK(pitch_share(sky, E) > 0.01);                      /* the tonic (the bass sits under the 80 Hz floor of the measure) */
    CHECK(pitch_share(sky, A) > 0.01);
    CHECK(pitch_share(sky, EB) < 0.01);                     /* never out of the scale... */
    CHECK(pitch_share(sky, F) < 0.01);
    CHECK(pitch_share(sky, CS) < 0.01);
    CHECK(pitch_share(sky, BB) < 0.01);
    CHECK(MUSIC_SKY_BPM > MUSIC_LAKE_BPM);                  /* the fastest of the loops */
}

/* Energy in [from, from + 30 ms) of the left channel. */
static double burst(const Music *music, int from)
{
    double sum = 0.0;
    const int n = MUSIC_RATE * 30 / 1000;
    for (int i = 0; i < n; i++) {
        const double v = (double)sample_at(music, from + i, 0);
        sum += v * v;
    }
    return sum / (double)n;
}

static void test_the_sky_hits_a_backbeat_on_every_beat(void)
{
    const Music *sky = soundtrack(MUSIC_TRACK_SKY);
    const int bar = MUSIC_SKY_SAMPLES_PER_BEAT * MUSIC_SKY_BEATS_PER_BAR;
    for (int beat = 0; beat < 4; beat++) {
        const int at = bar + beat * MUSIC_SKY_SAMPLES_PER_BEAT;                          /* the second bar: past the opening crash */
        const double hit = burst(sky, at + 40);
        const double before = burst(sky, at - MUSIC_SKY_SAMPLES_PER_BEAT / 4);           /* the sixteenth before it: between the eighths */
        CHECK(hit > 1.2 * before);                                                       /* a kick or a snare lands on each beat */
    }
    /* The sections open on a crash: the first and the ninth bars are louder in the highs than the bar after. */
    double highs_first = 0.0;
    double highs_second = 0.0;
    for (int i = 1; i < bar; i++) {
        const double a = (double)sample_at(sky, i, 0) - (double)sample_at(sky, i - 1, 0);
        const double c = (double)sample_at(sky, bar + i, 0) - (double)sample_at(sky, bar + i - 1, 0);
        highs_first += a * a;
        highs_second += c * c;
    }
    CHECK(highs_first > 1.05 * highs_second);
}

static void test_the_house_is_calmer_than_the_map(void)
{
    /* Calm: a slower pulse (80 against 100 BPM), softer peaks, a narrower swing in loudness from bar to bar. */
    CHECK(MUSIC_HOUSE_BPM < MUSIC_MAP_BPM);
    CHECK(MUSIC_CAVE_BPM < MUSIC_HOUSE_BPM);
    double peak_house = 0.0;
    double peak_map = 0.0;
    const Music *house = soundtrack(MUSIC_TRACK_HOUSE);
    const Music *map = soundtrack(MUSIC_TRACK_MAP);
    for (int i = 0; i < house->frames; i += 3) {
        peak_house = fmax(peak_house, fabs((double)sample_at(house, i, 0)));
    }
    for (int i = 0; i < map->frames; i += 3) {
        peak_map = fmax(peak_map, fabs((double)sample_at(map, i, 0)));
    }
    CHECK(peak_house < peak_map);
}

static void test_the_registry_names_and_refuses(void)
{
    CHECK(strcmp(music_track_name(MUSIC_TRACK_WINTER), "Winter Magic") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_MAP), "Over the Snowfields") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_HOUSE), "Sunday Morning") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_CAVE), "Beneath the Embers") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_LAKE), "Glimmer") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_SKY), "Afterburner") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_VILLAGE), "Sugar Plum Sleigh") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_FOUNDRY), "Caramel Foundry") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_WORKSHOP), "Clockwork Carol") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_BOILER), "Boiler Room") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_PASS), "Moonlit Pass") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_PASS_ROLL), "Avalanche") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_SLIDE), "Downhill Rush") == 0);
    CHECK(strlen(music_track_name(MUSIC_TRACK_SLIDE_STEEP)) > 0 && strlen(music_track_name(MUSIC_TRACK_SLIDE_AVALANCHE)) > 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_WRECK), "Frozen Shanty") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_WRECK_GUNS), "Guns Awake") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_STABLES), "Hay and Lanterns") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_STABLES_TENSE), "Hayloft Gallop") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_COUNT), "") == 0);
    CHECK(strcmp(music_track_name((MusicTrack)-1), "") == 0);
    Music music;
    CHECK(!music_track_render(MUSIC_TRACK_COUNT, &music));
    CHECK(music.data == NULL && music.frames == 0);
    CHECK(!music_track_render((MusicTrack)-1, &music));
    CHECK(!music_track_render(MUSIC_TRACK_MAP, NULL));
}

/* Blizzard Pass: sparse and haunting in B minor; the beat is the only difference between its two tracks, and it is a beat (the rolling one has more low energy on the beats). */
static void test_the_pass_is_haunting_in_b_minor_and_the_beat_is_the_difference(void)
{
    const Music *calm = soundtrack(MUSIC_TRACK_PASS);
    const Music *roll = soundtrack(MUSIC_TRACK_PASS_ROLL);
    CHECK(calm->frames == roll->frames);                                    /* one can follow the other while the loop goes on */
    CHECK(pitch_share(calm, B) > 0.05);                                     /* the drone: B... */
    CHECK(pitch_share(calm, FS) > 0.03);                                    /* ...and its fifth */
    CHECK(pitch_share(calm, D) > 0.03);                                     /* the minor third */
    CHECK(pitch_share(calm, AB) < 0.02);                                    /* never the flat fifth of the cave */
    CHECK(pitch_share(calm, C) < 0.02);
    /* The beat: the energy in the first 80 ms of each beat against the 80 ms before the next. */
    double on[2] = { 0.0, 0.0 };
    double off[2] = { 0.0, 0.0 };
    const Music *both[2] = { calm, roll };
    for (int m = 0; m < 2; m++) {
        for (int beat = 0; beat < MUSIC_PASS_BARS * MUSIC_PASS_BEATS_PER_BAR; beat++) {
            for (int i = 0; i < 3528; i++) {
                const float a = sample_at(both[m], beat * MUSIC_PASS_SAMPLES_PER_BEAT + 200 + i, 0);
                const float b = sample_at(both[m], (beat + 1) * MUSIC_PASS_SAMPLES_PER_BEAT - 3600 + i, 0);
                on[m] += (double)(a * a);
                off[m] += (double)(b * b);
            }
        }
    }
    CHECK(on[1] > on[0] * 1.2);                                             /* the rolling track hits harder on the beat... */
    CHECK(on[1] / off[1] > on[0] / off[0]);                                 /* ...and the beat stands out more from what is between */
}

/* The slide's three intensities: one score in D major, the same length, each louder in the low end and on the beat than the one before. */
static double low_share(const Music *music)
{
    double low = 0.0;
    double all = 0.0;
    float state = 0.0f;
    for (int i = 0; i < music->frames; i++) {
        const float x = sample_at(music, i, 0);
        state += 0.0141f * (x - state);                         /* a one-pole low-pass near 100 Hz */
        low += (double)(state * state);
        all += (double)(x * x);
    }
    return low / all;
}

static void test_the_slide_is_one_score_in_d_major_at_three_intensities(void)
{
    const Music *calm = soundtrack(MUSIC_TRACK_SLIDE);
    const Music *steep = soundtrack(MUSIC_TRACK_SLIDE_STEEP);
    const Music *avalanche = soundtrack(MUSIC_TRACK_SLIDE_AVALANCHE);
    CHECK(calm->frames == steep->frames && steep->frames == avalanche->frames);          /* one can follow the other while the loop goes on */
    CHECK(memcmp(calm->data, steep->data, 4096) != 0 && memcmp(steep->data, avalanche->data, 4096) != 0);
    CHECK(pitch_share(calm, D) > 0.05 && pitch_share(calm, A) > 0.03);                  /* D major: the tonic and the fifth... */
    CHECK(pitch_share(calm, FS) > 0.02);                                                /* ...the major third... */
    CHECK(pitch_share(calm, EB) < 0.02 && pitch_share(calm, AB) < 0.02);                /* ...nothing outside the scale */
    CHECK(low_share(avalanche) > low_share(calm) * 1.3);                                /* the sub-bass and the rumble join in the avalanche */
    CHECK(low_share(steep) > low_share(calm));                                          /* the kick joins from the Icefall */
    Music music;
    CHECK(!music_slide_render(&music, -1) && music.data == NULL && music.frames == 0);
    CHECK(!music_slide_render(&music, 3) && music.data == NULL);
}

static void test_the_slide_music_follows_where_he_is_on_the_mountain(void)
{
    StageList list = stage_list();
    const Stage *slide = stage_at(&list, stage_find(&list, "glacier-slide"));
    Game game;
    CHECK(game_init_stage(&game, 480, slide, 7u));
    const SlideCourse *course = game.slide.course;
    static const struct { SlideSection section; MusicTrack track; } k_rows[SLIDE_SECTION_COUNT] = {
        { SLIDE_SUMMIT, MUSIC_TRACK_SLIDE }, { SLIDE_PINE_RIDGE, MUSIC_TRACK_SLIDE }, { SLIDE_ICEFALL, MUSIC_TRACK_SLIDE_STEEP },
        { SLIDE_ALLEY, MUSIC_TRACK_SLIDE_STEEP }, { SLIDE_BOULDERS, MUSIC_TRACK_SLIDE_STEEP }, { SLIDE_AVALANCHE_RUN, MUSIC_TRACK_SLIDE_AVALANCHE },
    };
    for (int i = 0; i < SLIDE_SECTION_COUNT; i++) {
        game.slide.sledge.pos.x = course->section_x[k_rows[i].section] + 5.0f;
        CHECK(music_track_for_game(&game) == k_rows[i].track);
        CHECK(slide_music_level(&game) == (k_rows[i].track == MUSIC_TRACK_SLIDE ? 0 : k_rows[i].track == MUSIC_TRACK_SLIDE_STEEP ? 1 : 2));
    }
    game_free(&game);
}

/* Abandoned Mine: sparse and tense in E minor; the cart's rattle and the warm line are the only differences between its three tracks. */
static void test_the_mine_is_tense_in_e_minor_and_each_track_adds_one_thing(void)
{
    const Music *deep = soundtrack(MUSIC_TRACK_MINE);
    const Music *rail = soundtrack(MUSIC_TRACK_MINE_RAIL);
    const Music *warm = soundtrack(MUSIC_TRACK_MINE_WARM);
    CHECK(deep->frames == rail->frames && rail->frames == warm->frames && deep->frames == MUSIC_MINE_FRAMES);   /* one can follow the other while the loop goes on */
    CHECK(MUSIC_MINE_FRAMES == 32 * MUSIC_RATE);                            /* 8 bars at 60 BPM */
    CHECK(pitch_share(deep, E) > 0.1);                                      /* the drone: E... */
    CHECK(pitch_share(deep, B) > 0.05);                                     /* ...and its fifth */
    CHECK(pitch_share(deep, G) > 0.02);                                     /* the minor third */
    CHECK(pitch_share(deep, FS) < 0.03);                                    /* never the major third nor the leading note: nothing bright */
    CHECK(pitch_share(deep, EB) < 0.03);
    /* The rattle: the cart's track has more high-band energy (the rattle sits above 2 kHz) than the quiet one. */
    double high[2] = { 0.0, 0.0 };
    const Music *both[2] = { deep, rail };
    for (int m = 0; m < 2; m++) {
        for (int i = 1; i < both[m]->frames; i++) {
            const float d = sample_at(both[m], i, 0) - sample_at(both[m], i - 1, 0);
            high[m] += (double)(d * d);
        }
    }
    CHECK(high[1] > high[0] * 1.15);
    /* The warm line: more energy at the melody's notes (E4, G4, B4) than the quiet track has. */
    CHECK(pitch_share(warm, G) > pitch_share(deep, G) * 1.1);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_MINE), "Deep Quiet") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_MINE_RAIL), "Runaway") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_MINE_WARM), "Lamplight") == 0);
}

/* The Snow Fort: a marching chiptune in A minor in three intensities of one score; the tense run drops the bells and the kick for a snare roll, the fanfare brings the bells on every eighth. */
static void test_the_fort_marches_in_a_minor_and_each_intensity_changes_the_drums(void)
{
    const Music *march = soundtrack(MUSIC_TRACK_FORT);
    const Music *tense = soundtrack(MUSIC_TRACK_FORT_TENSE);
    const Music *fanfare = soundtrack(MUSIC_TRACK_FORT_FANFARE);
    CHECK(march->frames == tense->frames && tense->frames == fanfare->frames && march->frames == MUSIC_FORT_FRAMES);       /* one can follow another while the loop goes on */
    CHECK(pitch_share(march, A) > 0.5);                                        /* the march leans on its low A (the bass pedal): the home note */
    const double melody = pitch_share(march, D) + pitch_share(march, G) + pitch_share(march, C) + pitch_share(march, F) + pitch_share(march, B) + pitch_share(march, E);
    CHECK(melody > 0.08 && pitch_share(march, G) > 0.02 && pitch_share(march, D) > 0.02);        /* the tune above it: the minor scale's other notes */
    CHECK(pitch_share(march, CS) < 0.01 && pitch_share(march, EB) < 0.01 && pitch_share(march, FS) < 0.01 && pitch_share(march, BB) < 0.01);   /* nothing outside A minor */
    double high[3] = { 0.0, 0.0, 0.0 };                                        /* the bells and the snare live above 2 kHz */
    const Music *all[3] = { march, tense, fanfare };
    for (int m = 0; m < 3; m++) {
        for (int i = 1; i < all[m]->frames; i++) {
            const float d = sample_at(all[m], i, 0) - sample_at(all[m], i - 1, 0);
            high[m] += (double)(d * d);
        }
    }
    CHECK(high[2] > high[0] * 1.1);                                            /* the fanfare rings every eighth: brighter than the march */
    CHECK(memcmp(march->data, tense->data, 4096) != 0 && memcmp(march->data, fanfare->data, 4096) != 0);
    CHECK(!music_fort_render(&(Music){ 0 }, 3) && !music_fort_render(&(Music){ 0 }, -1));
    CHECK(strcmp(music_track_name(MUSIC_TRACK_FORT), "Gates of Frost") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_FORT_TENSE), "Gates of Frost (battlements)") == 0);
    CHECK(strcmp(music_track_name(MUSIC_TRACK_FORT_FANFARE), "Gates of Frost (keep)") == 0);
}

static void test_the_fort_music_follows_where_he_is_in_the_fort(void)
{
    StageList list = stage_list();
    const Stage *fort = stage_at(&list, stage_find(&list, "snow-fort"));
    Game game;
    CHECK(game_init_stage(&game, 480, fort, 7u));
    const FortLayout *lay = &game.fort.layout;
    game.player.body.pos.x = 100.0f;
    CHECK(fort_music_level(&game) == 0 && music_track_for_game(&game) == MUSIC_TRACK_FORT);            /* the ramparts */
    game.player.body.pos.x = (float)((lay->maze_first + 5) * TILE_SIZE);
    CHECK(fort_music_level(&game) == 0);                                                              /* the maze is still the march */
    game.player.body.pos.x = (float)((lay->battlement_first + 5) * TILE_SIZE);
    CHECK(fort_music_level(&game) == 1 && music_track_for_game(&game) == MUSIC_TRACK_FORT_TENSE);     /* the battlement run */
    game.player.body.pos.x = (float)((lay->keep_first + 5) * TILE_SIZE);
    CHECK(fort_music_level(&game) == 2 && music_track_for_game(&game) == MUSIC_TRACK_FORT_FANFARE);   /* the keep */
    game_free(&game);
    CHECK(fort_music_level(NULL) == 0);
    CHECK(game_init_stage(&game, 480, stage_at(&list, stage_find(&list, "frozen-forest")), 7u));
    CHECK(fort_music_level(&game) == 0);                                                              /* not the fort */
    game_free(&game);
}

static void test_the_music_follows_the_place(void)
{
    StageList list = stage_list();
    const Stage *cave = stage_at(&list, stage_find(&list, "ember-caverns"));
    const Stage *forest = stage_at(&list, stage_find(&list, "frozen-forest"));
    const Stage *lake = stage_at(&list, stage_find(&list, "glimmer-lake"));
    const Stage *sky = stage_at(&list, stage_find(&list, "aurora-ridge"));
    const Stage *village = stage_at(&list, stage_find(&list, "gingerbread-village"));
    const Stage *workshop = stage_at(&list, stage_find(&list, "elf-workshop"));
    const Stage *pass = stage_at(&list, stage_find(&list, "blizzard-pass"));
    const Stage *mine = stage_at(&list, stage_find(&list, "abandoned-mine"));
    Game game;
    CHECK(game_init_room(&game, 480, HOUSE_PLAYROOM));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_HOUSE);
    game_free(&game);
    CHECK(game_init_stage(&game, 480, cave, 7u));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_CAVE);
    game_free(&game);
    CHECK(game_init_stage(&game, 480, lake, 7u));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_LAKE);
    game_free(&game);
    CHECK(game_init_stage(&game, 480, sky, 7u));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_SKY);
    game_free(&game);
    CHECK(game_init_stage(&game, 480, village, 7u));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_VILLAGE);                  /* the street's sleigh ride... */
    game.player.body.pos.x = (float)((game.village.gate_first - VILLAGE_FOUNDRY_MUSIC_LEAD_COLS - 2) * TILE_SIZE);
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_VILLAGE);
    game.player.body.pos.x = (float)((game.village.gate_first - VILLAGE_FOUNDRY_MUSIC_LEAD_COLS + 1) * TILE_SIZE);
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_FOUNDRY);                  /* ...goes dark at the foundry */
    game_free(&game);
    CHECK(game_init_stage(&game, 480, workshop, 7u));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_WORKSHOP);                 /* the carol... */
    game.player.body.pos.x = (float)((game.workshop.layout.boiler_first - WORKSHOP_BOILER_MUSIC_LEAD_COLS - 2) * TILE_SIZE);
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_WORKSHOP);
    game.player.body.pos.x = (float)((game.workshop.layout.boiler_first - WORKSHOP_BOILER_MUSIC_LEAD_COLS + 1) * TILE_SIZE);
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_BOILER);                   /* ...goes industrial at the boiler hall */
    game_free(&game);
    CHECK(game_init_stage(&game, 480, pass, 7u));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_PASS);                     /* the pass: sparse and calm... */
    game.pass.avalanche.items[0] = (Snowball){ .active = true, .state = SNOWBALL_WARNING, .timer = SNOWBALL_WARN_TIME };
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_PASS_ROLL);                /* ...a ball announced: the beat builds... */
    game.pass.avalanche.items[0].state = SNOWBALL_ROLLING;
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_PASS_ROLL);                /* ...while it rolls... */
    game.pass.avalanche.items[0].state = SNOWBALL_BURSTING;
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_PASS);                     /* ...and is gone when it has burst */
    game_free(&game);
    static StageList wreck_list;
    wreck_list = stage_list();
    CHECK(game_init_stage(&game, 480, stage_at(&wreck_list, stage_find(&wreck_list, "icebound-wreck")), 7u));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_WRECK);                    /* the wreck: a slow shanty... */
    game.wreck.cannoneers.items[0].state = CANNONEER_LIGHTING;
    game.wreck.cannoneers.items[0].active = true;
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_WRECK_GUNS);               /* ...a fuse burns: the guns wake... */
    game.wreck.cannoneers.items[0].state = CANNONEER_IDLE;
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_WRECK);
    game.wreck.barrels.items[0] = (Barrel){ .active = true, .state = BARREL_ROLLING };
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_WRECK_GUNS);               /* ...or cargo rolls */
    game.wreck.barrels.items[0].state = BARREL_POPPING;
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_WRECK);
    game_free(&game);
    CHECK(game_init_stage(&game, 480, mine, 7u));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_MINE);                     /* the mine: sparse and tense... */
    game.player.body.pos.x = (float)((game.mine.layout.rail_first + MINE_RAIL_BOARD_COLS + 2) * TILE_SIZE);
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_MINE_RAIL);                /* ...the cart rattles on the Rail Run... */
    game.mine.torch_found = true;
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_MINE_WARM);                /* ...and a warmer line joins once the torch is his */
    game_free(&game);
    CHECK(game_init_stage(&game, 480, forest, 7u));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_WINTER);
    game_free(&game);
    CHECK(music_track_for_game(NULL) == MUSIC_TRACK_WINTER);
    static StageList stables_list;
    stables_list = stage_list();
    CHECK(game_init_stage(&game, 480, stage_at(&stables_list, stage_find(&stables_list, "reindeer-stables")), 7u));
    CHECK(!game_in_stables_loft(NULL) && !game_in_stables_loft(&game));
    CHECK(music_track_for_game(&game) == MUSIC_TRACK_STABLES);                  /* the stables: fiddles and sleigh bells... */
    game.player.body.pos.x = (float)(game.stables.layout.loft_first * TILE_SIZE + 4);
    CHECK(game_in_stables_loft(&game) && music_track_for_game(&game) == MUSIC_TRACK_STABLES_TENSE);   /* ...and a driving beat from the hayloft on */
    game_free(&game);
    CHECK(game_init_stage(&game, 480, forest, 7u));
    CHECK(!game_in_stables_loft(&game));
    game_free(&game);
}

/* Reindeer Stables: folk in G major, fiddle and bells; the tense track is the same score with a beat under it (more low energy, the same length so one follows the other). */
static void test_the_stables_are_folk_in_g_major_and_the_loft_adds_a_beat(void)
{
    const Music *calm = soundtrack(MUSIC_TRACK_STABLES);
    const Music *tense = soundtrack(MUSIC_TRACK_STABLES_TENSE);
    CHECK(calm->frames == tense->frames);
    CHECK(pitch_share(calm, G) > 0.08 && pitch_share(calm, D) > 0.1 && pitch_share(calm, B) > 0.08);     /* G major: tonic, fifth, major third */
    CHECK(pitch_share(calm, BB) < 0.02);                                                                  /* never the minor third */
    CHECK(pitch_share(tense, G) > 0.07);
    CHECK(low_share(tense) > low_share(calm));
    CHECK(memcmp(calm->data, tense->data, 4096 * sizeof *calm->data) != 0);
}

void test_music_tracks(void)
{
    test_the_slide_is_one_score_in_d_major_at_three_intensities();
    test_the_slide_music_follows_where_he_is_on_the_mountain();
    test_every_loop_is_a_whole_number_of_bars();
    test_every_loop_is_healthy_and_never_clips();
    test_every_loop_joins_without_a_click();
    test_a_loop_is_the_same_every_time();
    test_the_house_is_in_a_major_key_with_no_minor_third();
    test_the_map_is_in_d_major();
    test_every_loop_starts_at_once();
    test_the_cave_is_dark();
    test_the_lake_is_bright_and_in_d_major();
    test_the_village_is_jaunty_in_g_major_and_the_foundry_dark_in_f_sharp_minor();
    test_the_workshop_is_a_clockwork_carol_in_c_major_and_the_boiler_room_in_c_minor();
    test_the_pass_is_haunting_in_b_minor_and_the_beat_is_the_difference();
    test_the_mine_is_tense_in_e_minor_and_each_track_adds_one_thing();
    test_the_sky_is_rock_in_e_minor();
    test_the_sky_hits_a_backbeat_on_every_beat();
    test_the_house_is_calmer_than_the_map();
    test_the_stables_are_folk_in_g_major_and_the_loft_adds_a_beat();
    test_the_registry_names_and_refuses();
    test_the_fort_marches_in_a_minor_and_each_intensity_changes_the_drums();
    test_the_fort_music_follows_where_he_is_in_the_fort();
    test_the_music_follows_the_place();
}
