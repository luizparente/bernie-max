/*
 * test_enemy_ramp.c - The crowd thickens as the stage goes on: the same at the start, ENEMY_END_GAIN (50%) more at the
 * end, growing linearly in between, for the penguins and worms, the bats and the worms in the floor.
 */
#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/bat.h"
#include "npc/burrower.h"
#include "npc/enemy_ramp.h"
#include "npc/penguin.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "test.h"

enum {
    FLOOR_ROW = 11,
    FIRST = 20,
    LAST = 820,                 /* short enough for the pools (MAX_BURROWERS) never to run out */
    SEEDS = 60
};

static void test_the_gap_shrinks_in_proportion_to_progress(void)
{
    CHECK(enemy_ramp_gap(30, 100, 100, 700) == 30);                         /* the start: as it always was */
    CHECK(enemy_ramp_gap(30, 700, 100, 700) == 20);                         /* the end: 50% more to the tile, 30 / 1.5 */
    CHECK(enemy_ramp_gap(30, 400, 100, 700) == 24);                         /* half way: 25% more, 30 / 1.25 */
    CHECK(enemy_ramp_gap(30, 50, 100, 700) == 30);                          /* before the stretch: untouched */
    CHECK(enemy_ramp_gap(30, 900, 100, 700) == 20);                         /* past it: the end's */
    CHECK(enemy_ramp_gap(30, 5, 5, 5) == 30);                               /* a stretch of no length */
    CHECK(enemy_ramp_gap(30, 5, 9, 4) == 30);                               /* ...or a backwards one */
    CHECK(enemy_ramp_gap(1, 700, 100, 700) == 1);                           /* never under a tile */
    /* linear: the extra a quarter of the way is half the extra at half way */
    const float extra_quarter = 1000.0f / (float)enemy_ramp_gap(1000, 250, 0, 1000) - 1.0f;
    const float extra_half = 1000.0f / (float)enemy_ramp_gap(1000, 500, 0, 1000) - 1.0f;
    CHECK_NEAR(extra_half, 2.0f * extra_quarter, 0.01f);
    CHECK_NEAR(extra_half, ENEMY_END_GAIN * 0.5f, 0.01f);
}

/* How many are in the first quarter of the stretch and how many in the last, over many seeds. */
typedef struct Quarters {
    int first;
    int last;
} Quarters;

static void tally(Quarters *q, float x)
{
    const float span = (float)(LAST - FIRST) * (float)TILE_SIZE;
    const float along = (x - (float)FIRST * (float)TILE_SIZE) / span;
    q->first += along < 0.25f ? 1 : 0;
    q->last += along >= 0.75f ? 1 : 0;
}

/* The last quarter's density over the first's, with a straight ramp from 1 to 1.5: (1.4375 / 1.0625) = 1.35. */
static void check_thickening(const Quarters *q)
{
    CHECK(q->first > 100);
    const float ratio = (float)q->last / (float)q->first;
    CHECK(ratio > 1.2f && ratio < 1.5f);
}

static void test_bats_thicken_towards_the_end(void)
{
    Quarters q = { 0, 0 };
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        BatField bats;
        (void)bats_place(&bats, seed, FIRST, LAST, 16.0f);
        for (int i = 0; i < MAX_BATS; i++) {
            if (bats.items[i].active) {
                tally(&q, bats.items[i].pos.x);
            }
        }
    }
    check_thickening(&q);
}

static void test_the_worms_in_the_floor_thicken_towards_the_end(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, LAST + 40, 14));
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, FLOOR_ROW, TILE_GROUND);
        tilemap_set(&map, col, FLOOR_ROW + 1, TILE_GROUND);
    }
    Quarters q = { 0, 0 };
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        BurrowerField field;
        (void)burrowers_place(&field, &map, seed, FIRST, LAST, NULL);
        for (int i = 0; i < MAX_BURROWERS; i++) {
            if (field.items[i].active) {
                tally(&q, field.items[i].spot.x);
            }
        }
    }
    check_thickening(&q);

    /* the penguins, on the same floor */
    Quarters walkers = { 0, 0 };
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        PenguinField penguins;
        (void)penguins_place(&penguins, &map, seed, FIRST, LAST, 100);
        for (int i = 0; i < MAX_PENGUINS; i++) {
            if (penguins.items[i].active) {
                tally(&walkers, penguins.items[i].body.pos.x);
            }
        }
    }
    check_thickening(&walkers);
    tilemap_free(&map);
}

/*
 * The extra does not run on from level to level: each level, one after another as in the endless run (the next level's
 * seed comes from the last one's), begins again at the ordinary density and thickens to 50% more by its own goal.
 */
static void test_every_level_starts_over_at_the_ordinary_density(void)
{
    enum { CHAINS = 40, LEVELS = 3 };
    int first[LEVELS] = { 0 };
    int last[LEVELS] = { 0 };
    const LevelParams params = level_params_for_difficulty(0.5f);
    for (uint32_t chain = 1; chain <= CHAINS; chain++) {
        uint32_t seed = chain * 7919u;
        for (int k = 0; k < LEVELS; k++) {
            Level level;
            CHECK(level_generate(&level, &params, seed));
            const float from = (float)(SPAWN_COL + PENGUIN_START_MARGIN_COLS) * (float)TILE_SIZE;
            const float to = (float)(level.goal_col - PENGUIN_END_MARGIN_COLS) * (float)TILE_SIZE;
            for (int i = 0; i < MAX_PENGUINS; i++) {
                if (level.penguins.items[i].active) {
                    const float along = (level.penguins.items[i].body.pos.x - from) / (to - from);
                    first[k] += along < 0.25f ? 1 : 0;
                    last[k] += along >= 0.75f ? 1 : 0;
                }
            }
            level_free(&level);
            seed = level_next_seed(seed);
        }
    }
    for (int k = 0; k < LEVELS; k++) {
        CHECK(first[k] > 100);
        const float ratio = (float)last[k] / (float)first[k];
        CHECK(ratio > 1.15f && ratio < 1.6f);                                   /* every level thickens by its own end... */
        const float same = (float)first[k] / (float)first[0];
        CHECK(same > 0.85f && same < 1.15f);                                    /* ...from the same start, not from where the last one ended */
    }
}

void test_enemy_ramp(void)
{
    test_the_gap_shrinks_in_proportion_to_progress();
    test_bats_thicken_towards_the_end();
    test_the_worms_in_the_floor_thicken_towards_the_end();
    test_every_level_starts_over_at_the_ordinary_density();
}
