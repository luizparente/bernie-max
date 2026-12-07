#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "world/game.h"
#include "world/levelgen.h"
#include "test.h"
#include "world/tree.h"
#include "core/tuning.h"

#define SEEDS 24

static Level make_level(uint32_t seed, float difficulty)
{
    Level level;
    const LevelParams params = level_params_for_difficulty(difficulty);
    CHECK(level_generate(&level, &params, seed));
    return level;
}

/* Which tree stands at index `i`'s column, as a column number. */
static int tree_col(const Tree *tree)
{
    return (int)floorf(tree->base.x / (float)TILE_SIZE);
}

static void test_sizes_run_from_low_to_tall_in_whole_pixels(void)
{
    CHECK(tree_height(0) == (int)TREE_MIN_HEIGHT);
    CHECK(tree_height(TREE_SIZES - 1) == (int)TREE_MAX_HEIGHT);
    for (int size = 1; size < TREE_SIZES; size++) {
        CHECK(tree_height(size) > tree_height(size - 1));   /* every step is taller */
        CHECK(tree_width(size) >= tree_width(size - 1));
    }
    for (int size = 0; size < TREE_SIZES; size++) {
        CHECK(tree_width(size) % 2 == 1);                   /* the tip has a middle */
        CHECK(tree_width(size) < tree_height(size));        /* a pine is slim */
        CHECK(tree_height(size) > (int)PLAYER_HEIGHT);      /* taller than Bernie */
    }
    CHECK(tree_height(-5) == tree_height(0));               /* clamped */
    CHECK(tree_height(99) == tree_height(TREE_SIZES - 1));
    /* A reasonable range: from a bit over one and a half Bernies to three. */
    CHECK(tree_height(0) >= (int)(PLAYER_HEIGHT * 1.5f));
    CHECK(tree_height(TREE_SIZES - 1) <= (int)(PLAYER_HEIGHT * 3.5f));
}

static void test_a_tree_stands_where_it_is_put(void)
{
    TreeField trees;
    trees_clear(&trees);
    CHECK(trees_count(&trees) == 0);
    CHECK(trees_add(&trees, (Vec2){ 100.0f, 192.0f }, 3, 1, true, true));
    CHECK(trees_add(&trees, (Vec2){ 200.0f, 192.0f }, 99, -4, false, false));
    CHECK(trees_count(&trees) == 2);
    CHECK(trees.items[0].size == 3 && trees.items[0].look == 1);
    CHECK(trees.items[0].mirrored && trees.items[0].in_front);
    CHECK(trees.items[1].size == TREE_SIZES - 1 && trees.items[1].look == 0);
    for (int i = 2; i < MAX_TREES; i++) {
        CHECK(trees_add(&trees, (Vec2){ (float)i, 192.0f }, 0, 0, false, false));
    }
    CHECK(!trees_add(&trees, (Vec2){ 0.0f, 192.0f }, 0, 0, false, false));
}

static void test_placement_follows_the_rules(void)
{
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level = make_level(seed, 0.5f);
        const int first = 3 + TREE_EDGE_START_COLS;
        const int last = level.goal_col - TREE_EDGE_END_COLS;
        for (int i = 0; i < MAX_TREES; i++) {
            const Tree *tree = &level.trees.items[i];
            if (!tree->active) {
                continue;
            }
            const int col = tree_col(tree);
            CHECK(col >= first - 1 && col <= last + 1);     /* a pixel or two of jitter */
            CHECK(tree->size >= 0 && tree->size < TREE_SIZES);
            CHECK(tree->look >= 0 && tree->look < TREE_LOOKS);

            /* It stands on flat snowy ground, three tiles wide... */
            const int row = (int)(tree->base.y / (float)TILE_SIZE);
            CHECK_NEAR(tree->base.y, (double)(row * TILE_SIZE), 0.001);
            for (int dc = -1; dc <= 1; dc++) {
                CHECK(tilemap_get(&level.map, col + dc, row) == TILE_GROUND);
                CHECK(tilemap_is_snowy(&level.map, col + dc, row));
                /* ...with clear air above, as high as it is. */
                const int rows = (tree_height(tree->size) + TILE_SIZE - 1) / TILE_SIZE;
                for (int up = 1; up <= rows; up++) {
                    CHECK(tilemap_get(&level.map, col + dc, row - up) == TILE_EMPTY);
                }
            }
        }
        level_free(&level);
    }
}

static void test_trees_are_random_in_every_way(void)
{
    int counts[SEEDS];
    bool size_seen[TREE_SIZES] = { false };
    bool look_seen[TREE_LOOKS] = { false };
    int front = 0;
    int behind = 0;
    int mirrored = 0;
    int plain = 0;
    int shortest_gap = 1 << 20;
    int min_count = 1 << 20;
    int max_count = 0;

    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level = make_level(seed, 0.5f);
        counts[seed - 1] = trees_count(&level.trees);
        min_count = counts[seed - 1] < min_count ? counts[seed - 1] : min_count;
        max_count = counts[seed - 1] > max_count ? counts[seed - 1] : max_count;
        int previous = -1000;
        for (int i = 0; i < MAX_TREES; i++) {
            const Tree *tree = &level.trees.items[i];
            if (!tree->active) {
                continue;
            }
            size_seen[tree->size] = true;
            look_seen[tree->look] = true;
            front += tree->in_front ? 1 : 0;
            behind += tree->in_front ? 0 : 1;
            mirrored += tree->mirrored ? 1 : 0;
            plain += tree->mirrored ? 0 : 1;
            if (previous > -1000) {
                const int gap = tree_col(tree) - previous;
                shortest_gap = gap < shortest_gap ? gap : shortest_gap;
            }
            previous = tree_col(tree);
        }
        level_free(&level);
    }
    for (int size = 0; size < TREE_SIZES; size++) {
        CHECK(size_seen[size]);                             /* every size turns up */
    }
    for (int look = 0; look < TREE_LOOKS; look++) {
        CHECK(look_seen[look]);
    }
    CHECK(front > 0 && behind > 0);                         /* Bernie goes both ways */
    CHECK(mirrored > 0 && plain > 0);
    /* About the share asked for, give or take plenty. */
    const int total = front + behind;
    CHECK(front * 100 / total > TREE_FRONT_PERCENT - 20 &&
          front * 100 / total < TREE_FRONT_PERCENT + 20);
    /* "Here and there": some, never a wall of them. */
    CHECK(min_count >= 10);
    CHECK(shortest_gap >= 1);
    /* The number of trees is itself random: levels are not alike. */
    CHECK(max_count > min_count + 10);
    int distinct = 0;
    for (int i = 0; i < SEEDS; i++) {
        bool seen = false;
        for (int j = 0; j < i; j++) {
            seen = seen || counts[i] == counts[j];
        }
        distinct += seen ? 0 : 1;
    }
    CHECK(distinct >= SEEDS / 2);
}

static void test_trees_are_spread_out_not_a_forest(void)
{
    int open_stretches = 0;
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level = make_level(seed, 0.5f);
        const int count = trees_count(&level.trees);
        CHECK(count <= MAX_TREES);
        /* Never closer than the closest cluster, so about one in three columns at most. */
        CHECK(count * TREE_CLUSTER_MIN_COLS <= level.map.cols);
        /* Far fewer than that in practice: a column in ten is already a thick wood. */
        CHECK(count * 10 <= level.map.cols);
        int previous = 0;
        for (int i = 0; i < MAX_TREES; i++) {
            if (level.trees.items[i].active) {
                open_stretches += tree_col(&level.trees.items[i]) - previous >= 30 ? 1 : 0;
                previous = tree_col(&level.trees.items[i]);
            }
        }
        level_free(&level);
    }
    CHECK(open_stretches > 0);      /* in the sparse levels, whole screens of clear snow */
}

static void test_the_same_seed_gives_the_same_trees_and_never_moves_the_tiles(void)
{
    Level a = make_level(7, 0.5f);
    Level b = make_level(7, 0.5f);
    CHECK(memcmp(&a.trees, &b.trees, sizeof a.trees) == 0);
    CHECK(a.map.cols == b.map.cols &&
          memcmp(a.map.tiles, b.map.tiles,
                 (size_t)(a.map.cols * a.map.rows) * sizeof *a.map.tiles) == 0);

    /* Planting trees leaves the map alone, so the level is the same with or without. */
    TileMap copy = a.map;
    TileType *tiles = malloc((size_t)(a.map.cols * a.map.rows) * sizeof *tiles);
    CHECK(tiles != NULL);
    if (tiles != NULL) {
        memcpy(tiles, a.map.tiles, (size_t)(a.map.cols * a.map.rows) * sizeof *tiles);
        copy.tiles = tiles;
        TreeField again;
        trees_place(&again, &copy, 7, 9, a.goal_col - 6);
        CHECK(memcmp(tiles, a.map.tiles,
                     (size_t)(a.map.cols * a.map.rows) * sizeof *tiles) == 0);
        free(tiles);
    }

    Level c = make_level(8, 0.5f);
    CHECK(memcmp(&a.trees, &c.trees, sizeof a.trees) != 0);  /* another seed, other trees */
    level_free(&a);
    level_free(&b);
    level_free(&c);
}

static void test_trees_do_not_get_in_the_way(void)
{
    /* The game carries the level's trees; the test room, built to test moves, has none. */
    Game game;
    const LevelParams params = level_params_for_difficulty(0.5f);
    CHECK(game_init(&game, 480, 9, &params));
    CHECK(trees_count(&game.trees) > 10);
    game_free(&game);

    CHECK(game_init_test_room(&game, 480));
    CHECK(trees_count(&game.trees) == 0);
    game_free(&game);
}

static void test_trees_keep_clear_of_the_start_and_the_goal(void)
{
    for (uint32_t seed = 1; seed <= SEEDS; seed++) {
        Level level = make_level(seed, 0.2f);
        for (int i = 0; i < MAX_TREES; i++) {
            const Tree *tree = &level.trees.items[i];
            if (tree->active) {
                CHECK(tree->base.x > level.spawn.x + 4.0f * TILE_SIZE);
                CHECK(tree_col(tree) < level.goal_col - 4);
            }
        }
        level_free(&level);
    }
}

void test_tree(void)
{
    test_sizes_run_from_low_to_tall_in_whole_pixels();
    test_a_tree_stands_where_it_is_put();
    test_placement_follows_the_rules();
    test_trees_are_random_in_every_way();
    test_trees_are_spread_out_not_a_forest();
    test_the_same_seed_gives_the_same_trees_and_never_moves_the_tiles();
    test_trees_do_not_get_in_the_way();
    test_trees_keep_clear_of_the_start_and_the_goal();
}
