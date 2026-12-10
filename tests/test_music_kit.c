/*
 * test_music_kit.c - What every soundtrack is built from (sound/music_kit.h): the looping bus, tones, the pad, the
 * reverb and the master. Each is tried alone on a short loop, so what a track does with them is not in question.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "sound/dsp.h"
#include "sound/music_kit.h"
#include "test.h"

#define LOOP 44100

/* How many times a tone's sign changes over [from, to): twice its frequency, as long as it is one sine. */
static int crossings(const Tone *tone, int from, int to)
{
    int count = 0;
    for (int i = from + 1; i < to && i < tone->length; i++) {
        if ((tone->data[i - 1] < 0.0f) != (tone->data[i] < 0.0f)) {
            count++;
        }
    }
    return count;
}

static double tone_rms(const Tone *tone, int from, int to)
{
    double sum = 0.0;
    for (int i = from; i < to && i < tone->length; i++) {
        sum += (double)tone->data[i] * (double)tone->data[i];
    }
    return sqrt(sum / (double)(to - from));
}

static void test_the_bus_is_a_circle(void)
{
    Mix mix;
    CHECK(mix_init(&mix, 100));
    CHECK(mix.loop == 100);
    CHECK(mix_wrap(&mix, 0) == 0);
    CHECK(mix_wrap(&mix, 250) == 50);
    CHECK(mix_wrap(&mix, -1) == 99);
    CHECK(mix_wrap(&mix, -201) == 99);
    CHECK(mix_next(&mix, 5) == 6);
    CHECK(mix_next(&mix, 99) == 0);
    mix_put(&mix, 3, 0.5f, 0.25f, 0.5f);
    mix_put(&mix, 3, 0.5f, 0.25f, 1.0f);
    CHECK_NEAR(mix.l[3], 1.0, 1e-6);
    CHECK_NEAR(mix.r[3], 0.5, 1e-6);
    CHECK_NEAR(mix.send[3], 0.5 * 0.75 * 0.5 + 0.5 * 0.75 * 1.0, 1e-6);   /* the mono send, scaled */
    mix_free(&mix);
    CHECK(mix.l == NULL && mix.loop == 0);
}

static void test_a_tone_placed_late_wraps_to_the_start(void)
{
    Mix mix;
    CHECK(mix_init(&mix, 100));
    Tone tone;
    CHECK(kit_tone_alloc(&tone, 30));
    CHECK(tone.length == 30);
    for (int i = 0; i < 30; i++) {
        tone.data[i] = 1.0f;
    }
    mix_place(&mix, 90, &tone, 1.0f, -1.0f, 0.0f);          /* hard left, ten before the end */
    CHECK_NEAR(mix.l[95], 1.0, 1e-5);
    CHECK_NEAR(mix.r[95], 0.0, 1e-5);
    CHECK_NEAR(mix.l[5], 1.0, 1e-5);                         /* the rest came round to the start */
    CHECK_NEAR(mix.l[25], 0.0, 1e-5);                        /* and stopped */
    mix_place(&mix, -10, &tone, 1.0f, 1.0f, 0.0f);          /* before the start: it comes in from the end */
    CHECK_NEAR(mix.r[95], 1.0, 1e-5);
    mix_place(&mix, 0, NULL, 1.0f, 0.0f, 0.0f);             /* no tone: nothing */
    Tone empty = { NULL, 0 };
    mix_place(&mix, 0, &empty, 1.0f, 0.0f, 0.0f);
    CHECK_NEAR(mix.l[50], 0.0, 1e-6);
    free(tone.data);
    mix_free(&mix);
}

static void test_a_struck_tone_rings_at_its_pitch_and_dies(void)
{
    static const float ratio[2] = { 1.0f, 60.0f };          /* the second would alias: it is left out */
    static const float level[2] = { 1.0f, 1.0f };
    static const float decay[2] = { 1.0f, 1.0f };
    Tone tone;
    CHECK(kit_additive_tone(&tone, 441.0f, 1.0f, 2, ratio, level, decay, 0.3f));
    CHECK(tone.length == KIT_RATE);
    CHECK(fabsf(tone.data[0]) < 1e-6f);                      /* begins from nothing */
    CHECK(fabsf(tone.data[tone.length - 1]) < 1e-4f);        /* and ends in nothing */
    const int cycles = crossings(&tone, 100, 4410);          /* 0.098 s of 441 Hz: 86 sign changes */
    CHECK(cycles >= 84 && cycles <= 88);
    CHECK(tone_rms(&tone, 0, 4410) > 4.0 * tone_rms(&tone, 30000, 34410));      /* it decays */
    kit_add_click(&tone, 0.5f, 0.01f, 7u);
    CHECK(tone_rms(&tone, 0, 100) > 0.0);
    free(tone.data);
}

static void test_noise_is_shaped_in_time_and_in_band(void)
{
    Tone swell;
    CHECK(kit_noise_tone(&swell, 2.0f, 30.0f, 200.0f, 0.5f, 0.4f, 3u));
    const int half_second = KIT_RATE / 2;
    CHECK(tone_rms(&swell, 0, KIT_RATE / 20) < 0.2 * tone_rms(&swell, half_second - 2205, half_second + 2205));   /* swells in */
    CHECK(tone_rms(&swell, half_second, half_second + 4410) > 4.0 * tone_rms(&swell, 3 * KIT_RATE / 2, 3 * KIT_RATE / 2 + 4410));
    Tone hit;
    CHECK(kit_noise_tone(&hit, 0.2f, 5000.0f, 12000.0f, 0.0f, 0.03f, 3u));
    CHECK(tone_rms(&hit, 0, 2000) > 1e-3);                   /* a hit starts at once */
    /* a high band is fast: its first difference is as big as the signal itself */
    double diff = 0.0;
    for (int i = 1; i < 2000; i++) {
        diff += (double)(hit.data[i] - hit.data[i - 1]) * (double)(hit.data[i] - hit.data[i - 1]);
    }
    CHECK(sqrt(diff / 2000.0) > 0.8 * tone_rms(&hit, 0, 2000));
    /* a low band is slow */
    double slow = 0.0;
    for (int i = KIT_RATE / 4; i < KIT_RATE / 4 + 4000; i++) {
        slow += (double)(swell.data[i] - swell.data[i - 1]) * (double)(swell.data[i] - swell.data[i - 1]);
    }
    CHECK(sqrt(slow / 4000.0) < 0.3 * tone_rms(&swell, KIT_RATE / 4, KIT_RATE / 4 + 4000));
    free(swell.data);
    free(hit.data);
}

static void test_a_drum_falls_in_pitch(void)
{
    Tone drum;
    CHECK(kit_drum_tone(&drum, 200.0f, 50.0f, 0.04f, 0.5f, 0.2f, 0.1f));
    const int early = crossings(&drum, 200, 2400);           /* 50 ms near the start */
    const int late = crossings(&drum, 8000, 10200);          /* 50 ms later on */
    CHECK(early > late + 4);
    CHECK(fabsf(drum.data[0]) < 1e-3f);
    CHECK(tone_rms(&drum, 0, 2000) > 3.0 * tone_rms(&drum, 14000, 18000));
    free(drum.data);
}

static void test_a_guitar_chord_is_overdriven_dark_and_dies_by_its_decay(void)
{
    Tone chug;
    Tone ring;
    CHECK(kit_guitar_tone(&chug, 82.4f, 0.4f, 5.0f, 2600.0f, 0.07f));
    CHECK(kit_guitar_tone(&ring, 82.4f, 1.2f, 5.0f, 2600.0f, 0.9f));
    CHECK(fabsf(chug.data[0]) < 0.01f && fabsf(chug.data[chug.length - 1]) < 1e-4f);     /* no edges */
    /* A palm-muted chug is gone in a tenth of a second; the ringing chord is still there. */
    CHECK(tone_rms(&chug, 0, 2000) > 8.0 * tone_rms(&chug, 8000, 10000));
    CHECK(tone_rms(&ring, 0, 2000) < 2.0 * tone_rms(&ring, 22000, 24000));
    /* Overdrive: the clipper keeps it loud (a flat-topped wave: its rms is a large share of its peak). */
    float peak = 0.0f;
    for (int i = 0; i < 4000; i++) {
        peak = fmaxf(peak, fabsf(ring.data[i]));
    }
    CHECK(peak > 0.2f && tone_rms(&ring, 1000, 4000) > 0.55 * (double)peak);
    /* Opening the speaker up (a higher cutoff) brightens it: more zero crossings in the same stretch. */
    Tone bright;
    CHECK(kit_guitar_tone(&bright, 82.4f, 1.2f, 5.0f, 6000.0f, 0.9f));
    CHECK(crossings(&bright, 2000, 6000) > crossings(&ring, 2000, 6000));
    /* No standing offset. */
    double mean = 0.0;
    for (int i = 4000; i < 24000; i++) {
        mean += (double)ring.data[i];
    }
    CHECK(fabs(mean / 20000.0) < 0.02);
    free(chug.data);
    free(ring.data);
    free(bright.data);
}

static void test_a_mix_has_its_standing_offset_taken_off_and_stays_a_circle(void)
{
    Mix mix;
    CHECK(mix_init(&mix, 1000));
    for (int i = 0; i < 1000; i++) {
        mix_put(&mix, i, 0.5f + 0.2f * (float)(i % 2), -0.25f, 0.0f);
    }
    mix_remove_dc(&mix);
    double left = 0.0;
    double right = 0.0;
    for (int i = 0; i < 1000; i++) {
        left += (double)mix.l[i];
        right += (double)mix.r[i];
    }
    CHECK_NEAR(left / 1000.0, 0.0, 1e-5);
    CHECK_NEAR(right / 1000.0, 0.0, 1e-5);
    CHECK_NEAR(mix.l[1] - mix.l[0], 0.2, 1e-5);             /* the wave itself is untouched */
    mix_free(&mix);
}

static void test_a_pad_note_fades_in_and_out_and_wraps(void)
{
    Mix mix;
    CHECK(mix_init(&mix, LOOP));
    mix_pad_note(&mix, 30000, 60, 1.0f, 0.5f, 0.5f, 8000, 2000);      /* from 28000 to 40000, past the end of the loop */
    mix_pad_note(&mix, 30000, 60, 0.0f, 0.5f, 0.5f, 8000, 2000);
    double before = 0.0;
    double middle = 0.0;
    double after = 0.0;
    for (int i = 0; i < LOOP; i++) {
        const double v = (double)mix.l[i] * (double)mix.l[i];
        if (i < 28000 || i >= 40000 % LOOP) {
            if (i < 27900) {
                before += v;
            } else if (i > 40100) {
                after += v;
            }
        } else if (i > 31000 && i < 36000) {
            middle += v;
        }
    }
    CHECK(before == 0.0 && after == 0.0);
    CHECK(middle > 0.0);
    CHECK(fabsf(mix.l[28000]) < 1e-3f);
    CHECK(mix.send[33000] != 0.0f);
    mix_pad_note(&mix, LOOP - 1000, 48, 1.0f, 0.0f, 0.0f, 3000, 500);  /* it runs past the end: the rest lands at the start */
    CHECK(fabsf(mix.l[1500]) > 0.0f);
    mix_free(&mix);
}

static void test_the_reverb_answers_after_its_pre_delay_and_rings_on(void)
{
    static const ReverbSpec room = { 1.0f, 0.85f, 0.2f, 0.010f, 0.5f, 200.0f };
    Mix mix;
    CHECK(mix_init(&mix, LOOP));
    mix.send[20000] = 1.0f;                                  /* a single click into the send */
    mix_reverb(&mix, &room, 1.0f);
    const int pre = (int)(0.010f * KIT_RATE);
    /* two passes: the second keeps the tail that the first rang into the loop's start, so look at the energy only */
    double early = 0.0;
    double late = 0.0;
    bool finite = true;
    for (int i = 20000 + pre + 1000; i < 20000 + pre + 5000; i++) {
        early += (double)mix.l[i] * (double)mix.l[i];
    }
    for (int i = 40000; i < 43000; i++) {
        late += (double)mix.l[i] * (double)mix.l[i];
    }
    for (int i = 0; i < LOOP; i++) {
        finite = finite && isfinite(mix.l[i]) && isfinite(mix.r[i]);
    }
    CHECK(finite);
    CHECK(early > 0.0);
    CHECK(late > 0.0);
    CHECK(early > late);                                     /* it dies away */
    mix_free(&mix);
}

static void test_the_master_levels_the_mix_and_never_clips(void)
{
    static const MasterSpec spec = { 0.1f, 0.26f, 3.0f };
    Mix mix;
    CHECK(mix_init(&mix, LOOP));
    for (int i = 0; i < LOOP; i++) {
        const float s = 3.0f * sinf(DSP_TAU * 220.0f * (float)i / (float)KIT_RATE);
        mix.l[i] = s;
        mix.r[i] = 0.5f * s;
    }
    int16_t *out = malloc((size_t)LOOP * 2 * sizeof *out);
    CHECK(out != NULL);
    mix_master(&mix, &spec, out);
    double sum = 0.0;
    int peak = 0;
    for (int i = 0; i < LOOP * 2; i++) {
        sum += (double)out[i] * (double)out[i];
        peak = abs(out[i]) > peak ? abs(out[i]) : peak;
    }
    const double rms = sqrt(sum / (2.0 * LOOP)) / 32768.0;
    CHECK(rms > 0.05 && rms < 0.14);                         /* about the target, whatever the input's size */
    CHECK(peak < 32768);
    /* silence in, silence out */
    memset(mix.l, 0, (size_t)LOOP * sizeof *mix.l);
    memset(mix.r, 0, (size_t)LOOP * sizeof *mix.r);
    mix_master(&mix, &spec, out);
    int loudest = 0;
    for (int i = 0; i < LOOP * 2; i++) {
        loudest = abs(out[i]) > loudest ? abs(out[i]) : loudest;
    }
    CHECK(loudest == 0);
    free(out);
    mix_free(&mix);
}

void test_music_kit(void)
{
    test_the_bus_is_a_circle();
    test_a_tone_placed_late_wraps_to_the_start();
    test_a_struck_tone_rings_at_its_pitch_and_dies();
    test_noise_is_shaped_in_time_and_in_band();
    test_a_drum_falls_in_pitch();
    test_a_guitar_chord_is_overdriven_dark_and_dies_by_its_decay();
    test_a_mix_has_its_standing_offset_taken_off_and_stays_a_circle();
    test_a_pad_note_fades_in_and_out_and_wraps();
    test_the_reverb_answers_after_its_pre_delay_and_rings_on();
    test_the_master_levels_the_mix_and_never_clips();
}
