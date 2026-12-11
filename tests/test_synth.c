#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/tuning.h"
#include "sound/synth.h"
#include "test.h"

static int peak_of(const Sample *sample)
{
    int peak = 0;
    for (int i = 0; i < sample->length; i++) {
        peak = abs(sample->data[i]) > peak ? abs(sample->data[i]) : peak;
    }
    return peak;
}

/* Mean absolute level of the samples in [from, to), as a share of full scale. */
static double level_between(const Sample *sample, int from, int to)
{
    double sum = 0.0;
    for (int i = from; i < to && i < sample->length; i++) {
        sum += (double)abs(sample->data[i]);
    }
    return sum / (double)(to - from) / 32768.0;
}

static void test_every_sound_renders_audibly_and_never_clips(void)
{
    for (int id = 0; id < SOUND_COUNT; id++) {
        Sample sample;
        CHECK(synth_render((SoundId)id, &sample));
        CHECK(sample.data != NULL);
        CHECK_NEAR(sample.length, synth_duration((SoundId)id) * SYNTH_RATE, 1.0);

        const int peak = peak_of(&sample);
        CHECK(peak > 8000);             /* loud enough to hear (even the mild ones)... */
        CHECK(peak < 32767);            /* ...but never a clipped wave */
        if (!synth_is_loop((SoundId)id)) {
            CHECK(sample.data[sample.length - 1] == 0); /* ends without a click */
            CHECK(sample.data[0] == 0);                 /* ...and starts without one */
        }
        sample_free(&sample);
        CHECK(sample.data == NULL && sample.length == 0);
    }
}

static void test_rendering_is_the_same_every_time(void)
{
    for (int id = 0; id < SOUND_COUNT; id++) {
        Sample a;
        Sample b;
        CHECK(synth_render((SoundId)id, &a));
        CHECK(synth_render((SoundId)id, &b));
        CHECK(a.length == b.length);
        CHECK(memcmp(a.data, b.data, (size_t)a.length * sizeof *a.data) == 0);
        sample_free(&a);
        sample_free(&b);
    }
}

static void test_sounds_differ_from_each_other(void)
{
    Sample first;
    Sample second;
    for (int a = 0; a < SOUND_COUNT; a++) {
        for (int b = a + 1; b < SOUND_COUNT; b++) {
            CHECK(synth_render((SoundId)a, &first));
            CHECK(synth_render((SoundId)b, &second));
            const int common = first.length < second.length ? first.length
                                                             : second.length;
            CHECK(memcmp(first.data, second.data,
                         (size_t)common * sizeof *first.data) != 0);
            sample_free(&first);
            sample_free(&second);
        }
    }
}

static void test_each_sound_has_the_character_it_is_meant_to(void)
{
    Sample jump;
    Sample punch;
    Sample awake;
    CHECK(synth_render(SOUND_JUMP, &jump));
    CHECK(synth_render(SOUND_PUNCH, &punch));
    CHECK(synth_render(SOUND_SNOWMAN_AWAKE, &awake));

    /* The jump rises: count zero crossings early and late in the slide. */
    int early = 0;
    int late = 0;
    const int span = SYNTH_RATE / 50;                       /* 20 ms */
    for (int i = 1; i < span; i++) {
        early += (jump.data[i - 1] < 0) != (jump.data[i] < 0);
        late += (jump.data[SYNTH_RATE / 8 + i - 1] < 0) !=
                (jump.data[SYNTH_RATE / 8 + i] < 0);
    }
    CHECK(late > early + early / 2);

    /* A punch is a short crack: nearly all its energy is in the first half. */
    CHECK(level_between(&punch, 0, punch.length / 2) >
          4.0 * level_between(&punch, punch.length / 2, punch.length));

    /* The snowman's growl lingers: still sounding most of a second in. */
    CHECK(level_between(&awake, SYNTH_RATE * 6 / 10, SYNTH_RATE * 7 / 10) > 0.005);

    sample_free(&jump);
    sample_free(&punch);
    sample_free(&awake);
}

static int crossings(const Sample *sample, int from, int span)
{
    int count = 0;
    for (int i = from + 1; i < from + span; i++) {
        count += (sample->data[i - 1] < 0) != (sample->data[i] < 0);
    }
    return count;
}

/* The double jump (SOUND_DOUBLE_JUMP): a chirp that rises like the jump's but starts higher and gets higher quicker, never the same sound. */
static void test_the_double_jump_is_a_higher_quicker_chirp_than_the_jump(void)
{
    Sample jump;
    Sample twice;
    CHECK(synth_render(SOUND_JUMP, &jump));
    CHECK(synth_render(SOUND_DOUBLE_JUMP, &twice));
    CHECK(!synth_is_loop(SOUND_DOUBLE_JUMP));
    const int span = SYNTH_RATE / 50;
    CHECK(crossings(&twice, 0, span) > crossings(&jump, 0, span));                          /* higher to begin with */
    CHECK(crossings(&twice, SYNTH_RATE / 14, span) > crossings(&twice, 0, span) * 3 / 2);   /* and it rises */
    CHECK(crossings(&twice, SYNTH_RATE / 8, span) > crossings(&jump, SYNTH_RATE / 8, span));  /* and is higher than the jump's at every moment */
    CHECK(twice.length > SYNTH_RATE / 5 && twice.length < SYNTH_RATE / 2);                  /* short, and dying away */
    CHECK(level_between(&twice, twice.length * 3 / 4, twice.length) < 0.25 * level_between(&twice, 0, twice.length / 4));
    int same = 0;
    for (int i = 0; i < twice.length && i < jump.length; i++) {
        same += twice.data[i] == jump.data[i];
    }
    CHECK(same < twice.length / 20);
    sample_free(&jump);
    sample_free(&twice);
}

/* The golden boomerang's three sounds: what each is meant to do. */
static void test_the_boomerang_sounds(void)
{
    CHECK(!synth_is_loop(SOUND_BOOMERANG_THROW));
    CHECK(!synth_is_loop(SOUND_BOOMERANG_CATCH));
    CHECK(synth_is_loop(SOUND_BOOMERANG_WHIRR));
    CHECK(!synth_is_loop(SOUND_JUMP));
    CHECK(!synth_is_loop(SOUND_COUNT));

    Sample throw_sound;
    CHECK(synth_render(SOUND_BOOMERANG_THROW, &throw_sound));
    /* A charge that builds for 0.2 s, then the snap: the loudest stretch is
     * the instants around it, and the wind-up is quiet at its start. */
    const int snap = SYNTH_RATE / 5;
    CHECK(level_between(&throw_sound, 0, SYNTH_RATE / 20) <
          level_between(&throw_sound, snap - SYNTH_RATE / 20, snap));
    CHECK(level_between(&throw_sound, snap, snap + SYNTH_RATE / 20) >
          level_between(&throw_sound, snap + SYNTH_RATE / 2,
                        snap + SYNTH_RATE / 2 + SYNTH_RATE / 20));
    /* It trails off into the spin, still audible well after the snap. */
    CHECK(level_between(&throw_sound, SYNTH_RATE / 2, SYNTH_RATE * 6 / 10) > 0.005);
    sample_free(&throw_sound);

    Sample whirr;
    CHECK(synth_render(SOUND_BOOMERANG_WHIRR, &whirr));
    /* A loop: where it wraps the wave carries on as it does anywhere else. */
    int biggest_step = 0;
    for (int i = 1; i < whirr.length; i++) {
        const int step = abs(whirr.data[i] - whirr.data[i - 1]);
        biggest_step = step > biggest_step ? step : biggest_step;
    }
    CHECK(abs(whirr.data[0] - whirr.data[whirr.length - 1]) <= biggest_step);
    /* It chops: 7.5 passes a second, so loud and quiet halves of a cycle differ. */
    const int cycle = SYNTH_RATE * 2 / 15;
    double loudest = 0.0;
    double quietest = 1.0;
    for (int from = 0; from + cycle / 8 <= cycle; from += cycle / 8) {
        const double level = level_between(&whirr, from, from + cycle / 8);
        loudest = level > loudest ? level : loudest;
        quietest = level < quietest ? level : quietest;
    }
    CHECK(loudest > 1.5 * quietest);
    sample_free(&whirr);
}

static void test_unknown_sounds_are_refused(void)
{
    Sample sample;
    CHECK(!synth_render(SOUND_COUNT, &sample));
    CHECK(sample.data == NULL && sample.length == 0);
    CHECK(!synth_render((SoundId)-1, &sample));
    CHECK(synth_duration(SOUND_COUNT) == 0.0f);
    sample_free(&sample);       /* safe on an empty sample */
}

/* The red biplane's six sounds: two loops that join cleanly, an engine that catches, a note that climbs, a whistle that falls, a pop. */
static void test_the_plane_sounds(void)
{
    CHECK(synth_is_loop(SOUND_PLANE_ENGINE));
    CHECK(synth_is_loop(SOUND_PLANE_WIND));
    CHECK(!synth_is_loop(SOUND_PLANE_START) && !synth_is_loop(SOUND_PLANE_CLIMB));
    CHECK(!synth_is_loop(SOUND_PLANE_DIVE) && !synth_is_loop(SOUND_PLANE_BACKFIRE));
    const SoundId loops[2] = { SOUND_PLANE_ENGINE, SOUND_PLANE_WIND };
    for (int i = 0; i < 2; i++) {
        Sample loop;
        CHECK(synth_render(loops[i], &loop));
        int biggest = 0;
        for (int k = 1; k < loop.length; k++) {
            const int step = abs(loop.data[k] - loop.data[k - 1]);
            biggest = step > biggest ? step : biggest;
        }
        CHECK(abs(loop.data[0] - loop.data[loop.length - 1]) <= biggest);     /* the join is as smooth as anywhere in it */
        CHECK(level_between(&loop, 0, loop.length) > 0.05);                   /* and it is not a whisper */
        sample_free(&loop);
    }
    Sample engine;
    CHECK(synth_render(SOUND_PLANE_ENGINE, &engine));
    /* The cylinders fire 25 times a second: the loudness beats at that rate (a 40 ms period, 8 windows of 5 ms). */
    const int period = SYNTH_RATE / 25;
    double loudest = 0.0;
    double quietest = 1.0;
    for (int from = 0; from + period / 8 <= period; from += period / 8) {
        const double level = level_between(&engine, from, from + period / 8);
        loudest = level > loudest ? level : loudest;
        quietest = level < quietest ? level : quietest;
    }
    CHECK(loudest > 1.15 * quietest);
    sample_free(&engine);

    Sample start;
    CHECK(synth_render(SOUND_PLANE_START, &start));
    /* The engine catches: a spray at the start, then a drone that is still sounding at the end. */
    CHECK(level_between(&start, 0, SYNTH_RATE / 5) > 0.03);
    CHECK(level_between(&start, SYNTH_RATE * 6 / 10, SYNTH_RATE * 9 / 10) > 0.03);
    sample_free(&start);

    Sample backfire;
    CHECK(synth_render(SOUND_PLANE_BACKFIRE, &backfire));
    CHECK(level_between(&backfire, 0, SYNTH_RATE / 20) > 3.0 * level_between(&backfire, SYNTH_RATE / 5, SYNTH_RATE / 4));     /* a pop, then crackles */
    sample_free(&backfire);

    /* The climb swells as the nose comes up and is gone before it is held; the dive's rush swells in the middle and dies away at the end. */
    Sample climb;
    Sample dive;
    CHECK(synth_render(SOUND_PLANE_CLIMB, &climb));
    CHECK(synth_render(SOUND_PLANE_DIVE, &dive));
    CHECK(level_between(&climb, SYNTH_RATE / 5, SYNTH_RATE * 3 / 10) > 1.5 * level_between(&climb, 0, SYNTH_RATE / 100));
    CHECK(level_between(&climb, SYNTH_RATE / 5, SYNTH_RATE * 3 / 10) > 3.0 * level_between(&climb, SYNTH_RATE * 9 / 20, SYNTH_RATE / 2));
    CHECK(level_between(&dive, SYNTH_RATE / 5, SYNTH_RATE * 3 / 10) > 3.0 * level_between(&dive, SYNTH_RATE * 1 / 2, SYNTH_RATE * 11 / 20));
    CHECK(level_between(&dive, SYNTH_RATE / 5, SYNTH_RATE * 3 / 10) > 0.02);
    sample_free(&climb);
    sample_free(&dive);
}

/* Zero crossings a second in [from, to): a crude pitch for a tonal sound. */
static double crossings_per_second(const Sample *sample, int from, int to)
{
    int crossings = 0;
    for (int i = from + 1; i < to && i < sample->length; i++) {
        crossings += (sample->data[i - 1] < 0) != (sample->data[i] < 0) ? 1 : 0;
    }
    return (double)crossings * (double)SYNTH_RATE / (double)(to - from) / 2.0;
}

/* How many separate swells of loudness there are in [from, to) (windows of 10 ms, a swell begins where the level rises through half of its peak). */
static int swells_between(const Sample *sample, int from, int to)
{
    const int window = SYNTH_RATE / 100;
    double peak = 0.0;
    for (int i = from; i + window <= to; i += window) {
        const double level = level_between(sample, i, i + window);
        peak = level > peak ? level : peak;
    }
    int swells = 0;
    bool up = false;
    for (int i = from; i + window <= to; i += window) {
        const double level = level_between(sample, i, i + window);
        if (!up && level > 0.6 * peak) {
            up = true;
            swells++;
        } else if (up && level < 0.3 * peak) {
            up = false;
        }
    }
    return swells;
}

/* The evil birds', the struck plane's and the witch's sounds: each is a one-shot of its own character. */
static void test_the_bird_plane_crash_and_witch_sounds(void)
{
    const SoundId ids[7] = { SOUND_BIRD_FLAP, SOUND_BIRD_CAW, SOUND_BIRD_LUNGE, SOUND_BIRD_BUMP, SOUND_PLANE_CRASH, SOUND_WITCH_WHOOSH, SOUND_WITCH_LAUGH };
    Sample s[7];
    for (int i = 0; i < 7; i++) {
        CHECK(!synth_is_loop(ids[i]));
        CHECK(synth_render(ids[i], &s[i]));
        CHECK(level_between(&s[i], 0, s[i].length) > 0.02);                          /* audible */
        CHECK(abs(s[i].data[0]) < 400 && abs(s[i].data[s[i].length - 1]) < 400);       /* no click at either end */
        CHECK(peak_of(&s[i]) < 32000);
    }
    CHECK(s[0].length < SYNTH_RATE / 5);                                             /* a flap is short */
    CHECK(s[6].length == (int)(WITCH_LAUGH_SECONDS * (float)SYNTH_RATE + 0.5f) || abs(s[6].length - (int)(WITCH_LAUGH_SECONDS * (float)SYNTH_RATE)) <= 2);   /* the laugh is exactly as long as her laugh */
    /* The caw: two syllables, each falling. */
    CHECK(swells_between(&s[1], 0, s[1].length) == 2);
    CHECK(level_between(&s[1], SYNTH_RATE * 16 / 100, SYNTH_RATE * 19 / 100) < 0.25 * level_between(&s[1], 0, SYNTH_RATE / 10));       /* a gap between them... */
    CHECK(level_between(&s[1], SYNTH_RATE * 22 / 100, SYNTH_RATE * 32 / 100) > 4.0 * level_between(&s[1], SYNTH_RATE * 16 / 100, SYNTH_RATE * 19 / 100));   /* ...and the second is the bigger */
    /* The lunge is a shriek that bursts out and dies away as it falls. */
    CHECK(level_between(&s[2], SYNTH_RATE / 20, SYNTH_RATE / 8) > 4.0 * level_between(&s[2], SYNTH_RATE * 28 / 100, SYNTH_RATE * 33 / 100));
    /* The bump is a thump: loud at once, then dying. */
    CHECK(level_between(&s[3], 0, SYNTH_RATE / 20) > 2.5 * level_between(&s[3], SYNTH_RATE / 5, SYNTH_RATE / 4));
    /* The crash is the biggest of them: a crunch at the start, a tail that is still falling at the end. */
    CHECK(level_between(&s[4], 0, SYNTH_RATE / 20) > 0.08);
    CHECK(level_between(&s[4], 0, SYNTH_RATE / 20) > 3.0 * level_between(&s[4], SYNTH_RATE * 9 / 10, SYNTH_RATE));
    CHECK(level_between(&s[4], SYNTH_RATE / 2, SYNTH_RATE * 7 / 10) > 0.01);
    /* The whoosh swells in the middle and dies away at both ends. */
    CHECK(level_between(&s[5], s[5].length * 2 / 5, s[5].length * 3 / 5) > 3.0 * level_between(&s[5], 0, s[5].length / 20));
    CHECK(level_between(&s[5], s[5].length * 2 / 5, s[5].length * 3 / 5) > 3.0 * level_between(&s[5], s[5].length * 19 / 20, s[5].length));
    /* The laugh: a long wail that rises, then a run of "ha"s, then a rising screech. */
    CHECK(crossings_per_second(&s[6], SYNTH_RATE * 3 / 10, SYNTH_RATE * 4 / 10) > 150.0);
    const int from = (int)(WITCH_HA_FROM_SECONDS * (float)SYNTH_RATE);
    const int to = (int)(WITCH_HA_TO_SECONDS * (float)SYNTH_RATE);
    const int has = swells_between(&s[6], from, to);
    CHECK(has >= 6 && has <= 8);
    CHECK(crossings_per_second(&s[6], s[6].length * 9 / 10, s[6].length * 19 / 20) > 1.4 * crossings_per_second(&s[6], SYNTH_RATE * 3 / 10, SYNTH_RATE * 4 / 10));   /* the screech is much higher than the wail */
    for (int i = 0; i < 7; i++) {
        sample_free(&s[i]);
    }
}

void test_synth(void)
{
    test_the_bird_plane_crash_and_witch_sounds();
    test_the_plane_sounds();
    test_every_sound_renders_audibly_and_never_clips();
    test_rendering_is_the_same_every_time();
    test_sounds_differ_from_each_other();
    test_each_sound_has_the_character_it_is_meant_to();
    test_the_double_jump_is_a_higher_quicker_chirp_than_the_jump();
    test_the_boomerang_sounds();
    test_unknown_sounds_are_refused();
}
