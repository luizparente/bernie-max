#include "core/rng.h"
#include "test.h"

static void test_same_seed_same_stream(void)
{
    Rng a;
    Rng b;
    rng_seed(&a, 1234);
    rng_seed(&b, 1234);
    for (int i = 0; i < 100; i++) {
        CHECK(rng_next(&a) == rng_next(&b));
    }
}

static void test_seeds_are_unrelated(void)
{
    /* Neighbouring seeds, and seed 0, must not start alike or stall. */
    uint32_t first[8];
    for (uint32_t seed = 0; seed < 8; seed++) {
        Rng rng;
        rng_seed(&rng, seed);
        CHECK(rng.state != 0);
        first[seed] = rng_next(&rng);
        for (uint32_t earlier = 0; earlier < seed; earlier++) {
            CHECK(first[seed] != first[earlier]);
        }
    }
}

static void test_range_stays_inside_and_covers_it(void)
{
    Rng rng;
    rng_seed(&rng, 99);
    int seen[7] = { 0 };

    for (int i = 0; i < 2000; i++) {
        const int value = rng_range(&rng, -3, 3);
        CHECK(value >= -3 && value <= 3);
        if (value >= -3 && value <= 3) {
            seen[value + 3]++;
        }
    }
    for (int i = 0; i < 7; i++) {
        CHECK(seen[i] > 200);       /* about 285 each: roughly uniform */
    }
}

static void test_range_degenerate_cases(void)
{
    Rng rng;
    rng_seed(&rng, 5);
    CHECK(rng_range(&rng, 4, 4) == 4);
    CHECK(rng_range(&rng, 9, 2) == 9);          /* empty range: low */
    CHECK(rng_range(&rng, 0, 0) == 0);
    for (int i = 0; i < 100; i++) {             /* full int span, no overflow */
        (void)rng_range(&rng, -2147483647 - 1, 2147483647);
    }
}

static void test_percent_extremes_and_rate(void)
{
    Rng rng;
    rng_seed(&rng, 7);
    int hits = 0;

    for (int i = 0; i < 1000; i++) {
        CHECK(!rng_percent(&rng, 0));
        CHECK(rng_percent(&rng, 100));
        hits += rng_percent(&rng, 30) ? 1 : 0;
    }
    CHECK(hits > 240 && hits < 360);
}

static void test_float_range(void)
{
    Rng rng;
    rng_seed(&rng, 11);
    for (int i = 0; i < 1000; i++) {
        const float value = rng_float(&rng, -2.0f, 5.0f);
        CHECK(value >= -2.0f && value < 5.0f);
    }
}

static void test_hash_scrambles(void)
{
    CHECK(rng_hash(1) != rng_hash(2));
    CHECK(rng_hash(1) == rng_hash(1));
}

static void test_the_one_seed_that_hashes_to_zero_still_gives_a_stream(void)
{
    /* rng_hash is a bijection with rng_hash(0) == 0, so exactly one seed would leave xorshift stuck. */
    Rng rng;
    rng_seed(&rng, 0x61C88647u);
    CHECK(rng.state != 0);
    CHECK(rng_next(&rng) != 0);
    CHECK(rng_next(&rng) != rng_next(&rng));
}

void test_rng(void)
{
    test_same_seed_same_stream();
    test_seeds_are_unrelated();
    test_range_stays_inside_and_covers_it();
    test_range_degenerate_cases();
    test_percent_extremes_and_rate();
    test_float_range();
    test_hash_scrambles();
    test_the_one_seed_that_hashes_to_zero_still_gives_a_stream();
}
