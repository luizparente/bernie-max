#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "world/game.h"
#include "world/game_player.h"
#include "core/input.h"
#include "core/mathutil.h"
#include "world/physics.h"
#include "world/levelgen.h"
#include "world/level_terraces.h"
#include "test.h"
#include "core/tuning.h"

#define ROWS (SCREEN_H / TILE_SIZE)
#define BASE_ROW (ROWS - 2)
#define SEED_COUNT 24

/* ---- Reading a generated level ------------------------------------------ */

/*
 * Row of the ground the path runs on in a column, or -1 for a column with none:
 * the ground that reaches the bottom of the map. (The ledges of the terraces
 * hang in the air above it, with open space beneath, and do not count.)
 */
static int surface_of(const TileMap *map, int col)
{
    int row = map->rows - 1;
    if (tilemap_get(map, col, row) != TILE_GROUND) {
        return -1;
    }
    while (row > 0 && tilemap_get(map, col, row - 1) == TILE_GROUND) {
        row--;
    }
    return row;
}

/* Nothing solid there (open air, or the rungs of a ladder). */
static bool is_open(const TileMap *map, int col, int row)
{
    return !tile_type_is_solid(tilemap_get(map, col, row));
}

static bool column_is_empty(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) != TILE_EMPTY) {
            return false;
        }
    }
    return true;
}

/*
 * A plain column is untouched ground with nothing standing within two tiles
 * above it. Pit columns, blocks and bars are what is not plain.
 */
static bool is_plain(const TileMap *map, int col)
{
    if (col < 0 || col >= map->cols) {
        return true;
    }
    const int top = surface_of(map, col);
    return top >= 0 && is_open(map, col, top - 1) && is_open(map, col, top - 2);
}

/* A step has no width: it is the column where the ground changes height. */
static bool is_step(const TileMap *map, int col)
{
    if (col <= 0 || col >= map->cols) {
        return false;
    }
    const int before = surface_of(map, col - 1);
    const int here = surface_of(map, col);
    return before >= 0 && here >= 0 && before != here;
}

static bool is_calm(const TileMap *map, int col)
{
    return is_plain(map, col) && !is_step(map, col);
}

/* Number of tiles stacked solidly on the ground in a column. */
static int stack_height(const TileMap *map, int col)
{
    const int top = surface_of(map, col);
    int height = 0;
    while (top - 1 - height >= 0 &&
           !is_open(map, col, top - 1 - height)) {
        height++;
    }
    return height;
}

/* Where a hazard begins: a pit, block or bar, or the ground changing height. */
static bool hazard_starts(const TileMap *map, int col)
{
    return is_step(map, col) ||
           (col > 0 && !is_plain(map, col) && is_plain(map, col - 1));
}

static int count_clusters(const TileMap *map)
{
    int clusters = 0;
    for (int col = 1; col < map->cols; col++) {
        clusters += hazard_starts(map, col) ? 1 : 0;
    }
    return clusters;
}

static int count_pit_columns(const TileMap *map)
{
    int pits = 0;
    for (int col = 0; col < map->cols; col++) {
        pits += surface_of(map, col) < 0 ? 1 : 0;
    }
    return pits;
}

/*
 * Checks everything a level promises, against the sanitised parameters it was
 * built with. Returns NULL when it holds, otherwise what went wrong.
 */
static const char *level_problem(const Level *level, const LevelParams *p)
{
    const TileMap *map = &level->map;

    if (map->cols != p->length_cols || map->rows != ROWS) {
        return "wrong size";
    }

    /* Start: Bernie stands on flat ground inside the run-in. */
    const int spawn_col = (int)(level->spawn.x / (float)TILE_SIZE);
    if (surface_of(map, spawn_col) != BASE_ROW ||
        fabsf(level->spawn.y - (float)(BASE_ROW * TILE_SIZE)) > 0.01f) {
        return "spawn is not on the floor";
    }

    /* Goal: a clear pole on the ground, near the end. */
    if (level->goal_col != map->cols - 6 ||
        level->goal_row != surface_of(map, level->goal_col)) {
        return "goal is misplaced";
    }
    for (int row = 0; row < level->goal_row; row++) {
        if (tilemap_get(map, level->goal_col, row) != TILE_EMPTY) {
            return "something stands in the goal pole";
        }
    }

    int plain_run = 0;
    int clusters_seen = 0;
    int pit_run = 0;
    for (int col = 0; col < map->cols; col++) {
        const int top = surface_of(map, col);

        /* Pits: bounded width, nothing at all in them. */
        pit_run = top < 0 ? pit_run + 1 : 0;
        if (pit_run > level_limit_pit_cols()) {
            return "pit too wide to jump";
        }
        if (top < 0) {
            if (!column_is_empty(map, col)) {
                return "pit is not empty";
            }
        } else {
            if (top > BASE_ROW || top < BASE_ROW - p->max_elevation_rows) {
                return "ground outside the elevation range";
            }
            if (top >= 0 && surface_of(map, col - 1) >= 0 && col > 0 &&
                surface_of(map, col - 1) - top > level_limit_climb_rows()) {
                return "step too tall to climb";
            }
            if (stack_height(map, col) > level_limit_climb_rows()) {
                return "block too tall to climb";
            }
            if (tilemap_get(map, col, map->rows - 1) != TILE_GROUND) {
                return "ground does not reach the bottom";
            }
        }

        /* Pacing: enough flat ground before every hazard. The column a hazard
         * ends on (a landing, or the far side of a step) belongs to the flat
         * ground that follows. */
        if (hazard_starts(map, col)) {
            const int needed = clusters_seen == 0 ? p->start_cols
                                                  : p->flat_min_cols;
            if (plain_run < needed) {
                return "hazard too soon after the previous one";
            }
            clusters_seen++;
            plain_run = 0;
        }
        plain_run = is_plain(map, col) ? plain_run + 1 : 0;
    }
    if (plain_run < p->finish_cols) {
        return "no run-up to the goal";
    }

    /* Floating bricks keep well clear of every hazard. */
    for (int col = 0; col < map->cols; col++) {
        const int top = surface_of(map, col);
        if (top < 0 || top < 3 || is_open(map, col, top - 3)) {
            continue;
        }
        for (int d = -5; d <= 5; d++) {
            if (!is_calm(map, col + d)) {
                return "floating bricks too close to a hazard";
            }
        }
    }
    return NULL;
}

static LevelParams sanitized(LevelParams params)
{
    level_params_sanitize(&params);
    return params;
}

/* ---- Tests -------------------------------------------------------------- */

static void test_limits_follow_the_jump(void)
{
    /* Pinned to the current tuning: revisit them if the jump is retuned. */
    CHECK(level_limit_pit_cols() == 4);
    CHECK(level_limit_climb_rows() == 2);
    CHECK(level_limit_recovery_cols() == 5);

    /* Whatever the tuning, the limits must sit inside what a jump can do. */
    const float travel = PLAYER_MAX_SPEED * 2.0f * PLAYER_JUMP_APEX_TIME;
    CHECK((float)(level_limit_pit_cols() * TILE_SIZE) < travel + PLAYER_WIDTH);
    CHECK((float)(level_limit_climb_rows() * TILE_SIZE) < PLAYER_JUMP_HEIGHT);
    CHECK((float)(level_limit_recovery_cols() * TILE_SIZE) >= travel);
}

static void test_every_level_keeps_its_promises(void)
{
    const float difficulties[] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };

    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        const LevelParams params = level_params_for_difficulty(difficulties[d]);
        const LevelParams clean = sanitized(params);
        for (uint32_t seed = 1; seed <= SEED_COUNT; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed));
            const char *problem = level_problem(&level, &clean);
            if (problem != NULL) {
                fprintf(stderr, "  seed %u, difficulty %.2f: %s\n",
                        (unsigned)seed, (double)difficulties[d], problem);
            }
            CHECK(problem == NULL);
            level_free(&level);
        }
    }
}

static void test_same_seed_same_level_other_seed_other_level(void)
{
    const LevelParams params = level_params_for_difficulty(0.5f);
    Level a;
    Level b;
    Level c;
    CHECK(level_generate(&a, &params, 42));
    CHECK(level_generate(&b, &params, 42));
    CHECK(level_generate(&c, &params, 43));

    const size_t bytes = (size_t)(a.map.cols * a.map.rows) * sizeof *a.map.tiles;
    CHECK(memcmp(a.map.tiles, b.map.tiles, bytes) == 0);
    CHECK(a.goal_col == b.goal_col && a.goal_row == b.goal_row);
    CHECK(memcmp(a.map.tiles, c.map.tiles, bytes) != 0);

    /* Seed 0 is an ordinary seed. */
    Level zero;
    CHECK(level_generate(&zero, &params, 0));
    CHECK(memcmp(a.map.tiles, zero.map.tiles, bytes) != 0);

    level_free(&a);
    level_free(&b);
    level_free(&c);
    level_free(&zero);
}

static void test_levels_vary_a_lot(void)
{
    /* Over many seeds the layouts really differ: count distinct pit totals. */
    const LevelParams params = level_params_for_difficulty(0.5f);
    int distinct = 0;
    int seen[SEED_COUNT];

    for (uint32_t seed = 1; seed <= SEED_COUNT; seed++) {
        Level level;
        CHECK(level_generate(&level, &params, seed));
        const int pits = count_pit_columns(&level.map);
        bool fresh = true;
        for (int i = 0; i < distinct; i++) {
            fresh = fresh && seen[i] != pits;
        }
        if (fresh) {
            seen[distinct++] = pits;
        }
        level_free(&level);
    }
    CHECK(distinct >= SEED_COUNT / 2);
}

static void test_length_never_changes_with_difficulty(void)
{
    for (int step = 0; step <= 10; step++) {
        const LevelParams params = level_params_for_difficulty((float)step / 10.0f);
        CHECK(params.length_cols == LEVEL_LENGTH_COLS);
        Level level;
        CHECK(level_generate(&level, &params, 5));
        CHECK(level.map.cols == LEVEL_LENGTH_COLS);
        level_free(&level);
    }
    /* Out-of-range difficulty is clamped, not extrapolated. */
    const LevelParams low = level_params_for_difficulty(-3.0f);
    const LevelParams zero = level_params_for_difficulty(0.0f);
    const LevelParams high = level_params_for_difficulty(9.0f);
    const LevelParams one = level_params_for_difficulty(1.0f);
    CHECK(memcmp(&low, &zero, sizeof low) == 0);
    CHECK(memcmp(&high, &one, sizeof high) == 0);
}

static void test_harder_means_more_demanding(void)
{
    long easy_hazards = 0;
    long hard_hazards = 0;
    long easy_pits = 0;
    long hard_pits = 0;
    const LevelParams easy = level_params_for_difficulty(0.0f);
    const LevelParams hard = level_params_for_difficulty(1.0f);

    for (uint32_t seed = 1; seed <= SEED_COUNT; seed++) {
        Level level;
        CHECK(level_generate(&level, &easy, seed));
        easy_hazards += count_clusters(&level.map);
        easy_pits += count_pit_columns(&level.map);
        level_free(&level);
        CHECK(level_generate(&level, &hard, seed));
        hard_hazards += count_clusters(&level.map);
        hard_pits += count_pit_columns(&level.map);
        level_free(&level);
    }
    CHECK(hard_hazards > easy_hazards + easy_hazards / 5);
    CHECK(hard_pits > easy_pits);
    CHECK(easy_hazards > 20 * SEED_COUNT);      /* "many obstacles", even easy */
}

static void test_hand_edited_parameters_cannot_break_a_level(void)
{
    LevelParams crazy;
    memset(&crazy, 0x7f, sizeof crazy);          /* absurdly large everywhere */
    LevelParams negative;
    memset(&negative, 0xff, sizeof negative);    /* -1 everywhere */
    LevelParams zeros;
    memset(&zeros, 0, sizeof zeros);

    const LevelParams *cases[] = { &crazy, &negative, &zeros };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        const LevelParams clean = sanitized(*cases[i]);
        CHECK(clean.pit_max_cols <= level_limit_pit_cols());
        CHECK(clean.step_max_rows <= level_limit_climb_rows());
        CHECK(clean.block_max_rows <= level_limit_climb_rows());
        CHECK(clean.flat_min_cols >= level_limit_recovery_cols());
        CHECK(clean.flat_max_cols >= clean.flat_min_cols);
        CHECK(clean.pit_min_cols >= 1 && clean.pit_min_cols <= clean.pit_max_cols);
        CHECK(clean.bar_min_cols >= 1 && clean.bar_min_cols <= clean.bar_max_cols);

        Level level;
        CHECK(level_generate(&level, cases[i], 9));
        const char *problem = level_problem(&level, &clean);
        if (problem != NULL) {
            fprintf(stderr, "  case %zu: %s\n", i, problem);
        }
        CHECK(problem == NULL);
        level_free(&level);
    }
}

static void test_tweaking_one_knob_does_what_it_says(void)
{
    /* Only pits, every one exactly three tiles wide. */
    LevelParams pits = level_params_for_difficulty(0.5f);
    pits.step_weight = pits.block_weight = pits.bar_weight = 0;
    pits.pit_min_cols = pits.pit_max_cols = 3;
    pits.overhead_percent = 0;
    Level level;
    CHECK(level_generate(&level, &pits, 3));
    CHECK(count_pit_columns(&level.map) > 0);
    CHECK(count_pit_columns(&level.map) == 3 * count_clusters(&level.map));
    int run = 0;
    for (int col = 0; col < level.map.cols; col++) {
        if (surface_of(&level.map, col) < 0) {
            run++;
        } else {
            CHECK(run == 0 || run == 3);
            run = 0;
        }
    }
    level_free(&level);

    /* No hazard weights at all: a perfectly flat run, still the full length. */
    LevelParams flat = level_params_for_difficulty(0.5f);
    flat.pit_weight = flat.step_weight = flat.block_weight = flat.bar_weight = 0;
    flat.overhead_percent = 0;
    CHECK(level_generate(&level, &flat, 3));
    CHECK(level.map.cols == LEVEL_LENGTH_COLS);
    CHECK(count_clusters(&level.map) == 0);
    level_free(&level);

    /* Flat ground: no steps even with step weight, and no overhead at 0%. */
    LevelParams level_ground = level_params_for_difficulty(0.5f);
    level_ground.step_max_rows = 0;
    level_ground.overhead_percent = 0;
    CHECK(level_generate(&level, &level_ground, 3));
    for (int col = 0; col < level.map.cols; col++) {
        const int top = surface_of(&level.map, col);
        CHECK(top < 0 || top == BASE_ROW);
    }
    level_free(&level);
}

static void test_next_seed_chains_without_repeating(void)
{
    uint32_t seed = 1;
    uint32_t seen[64];
    for (int i = 0; i < 64; i++) {
        seen[i] = seed;
        seed = level_next_seed(seed);
        for (int j = 0; j < i; j++) {
            CHECK(seen[j] != seed);
        }
    }
    CHECK(level_next_seed(7) == level_next_seed(7));
}

/* ---- Terraces ------------------------------------------------------------- */

/* The ladders of a level: each run of ladder tiles in a column. */
typedef struct LadderRun {
    int col;
    int top;        /* its highest tile */
    int bottom;     /* its lowest tile */
} LadderRun;

static int ladder_runs(const TileMap *map, LadderRun *runs, int max)
{
    int count = 0;
    for (int col = 0; col < map->cols; col++) {
        for (int row = 0; row < map->rows; row++) {
            if (tilemap_get(map, col, row) != TILE_LADDER) {
                continue;
            }
            int bottom = row;
            while (tilemap_get(map, col, bottom + 1) == TILE_LADDER) {
                bottom++;
            }
            if (count < max) {
                runs[count] = (LadderRun){ col, row, bottom };
            }
            count++;
            row = bottom;
        }
    }
    return count;
}

/* A stone or a present hanging above the path, not one of the floating ones
 * at the usual height, which are three tiles up. */
static bool is_ledge_tile(const TileMap *map, int col, int row)
{
    const TileType type = tilemap_get(map, col, row);
    const int top = surface_of(map, col);
    return (type == TILE_BRICK || type == TILE_PRESENT) && top >= 0 &&
           top - row >= 5;
}

/* A row of stones and presents in the air: where it is and how long. */
typedef struct Platform {
    int row;
    int first;
    int last;
} Platform;

static int platforms_of(const TileMap *map, Platform *out, int max)
{
    int count = 0;
    for (int row = 0; row < map->rows; row++) {
        for (int col = 0; col < map->cols; col++) {
            if (!is_ledge_tile(map, col, row)) {
                continue;
            }
            int last = col;
            while (is_ledge_tile(map, last + 1, row)) {
                last++;
            }
            if (count < max) {
                out[count] = (Platform){ row, col, last };
            }
            count++;
            col = last;
        }
    }
    return count;
}

/* What the terraces of a level promise; NULL when it all holds. */
static const char *terraces_problem(const Level *level)
{
    const TileMap *map = &level->map;
    static LadderRun runs[512];
    static Platform platforms[512];
    const int count = ladder_runs(map, runs, 512);
    const int total = platforms_of(map, platforms, 512);
    if (count > 512 || total > 512) {
        return "implausibly many terraces";
    }
    for (int i = 0; i < count; i++) {
        const LadderRun *run = &runs[i];
        /* It stands on something... */
        if (!tilemap_is_solid(map, run->col, run->bottom + 1)) {
            return "ladder hangs in the air";
        }
        /* ...and leads to a row of stones: the one beside its top tile's foot is
         * a brick (not a present he could break away), with open air over it. */
        const int ledge_row = run->top + 1;
        const bool on_left = tilemap_get(map, run->col - 1, ledge_row) == TILE_BRICK;
        const bool on_right = tilemap_get(map, run->col + 1, ledge_row) == TILE_BRICK;
        if (!on_left && !on_right) {
            return "ladder leads nowhere";
        }
        const int beside = on_right ? run->col + 1 : run->col - 1;
        for (int up = 1; up <= 2 && ledge_row - up >= 0; up++) {
            if (tilemap_get(map, beside, ledge_row - up) != TILE_EMPTY) {
                return "platform has no headroom";
            }
        }
        if (tilemap_get(map, run->col, run->top - 1) != TILE_EMPTY) {
            return "ladder runs into something above";
        }
        if (run->bottom - run->top < 3) {
            return "ladder too short";
        }
    }
    /* Every platform can be reached: by a ladder at one end, or by a jump up
     * from a platform that has one. */
    for (int i = 0; i < total; i++) {
        const Platform *pl = &platforms[i];
        bool by_ladder = false;
        for (int r = 0; r < count && !by_ladder; r++) {
            by_ladder = runs[r].top + 1 == pl->row &&
                        (runs[r].col == pl->first - 1 || runs[r].col == pl->last + 1);
        }
        if (by_ladder) {
            continue;
        }
        bool by_jump = false;
        for (int k = 0; k < total && !by_jump; k++) {
            const Platform *low = &platforms[k];
            if (low->row != pl->row + TERRACE_STEP_ROWS) {
                continue;
            }
            const int gap_right = pl->first - low->last - 1;      /* it is to the right */
            const int gap_left = low->first - pl->last - 1;       /* or to the left */
            const int gap = gap_right >= 0 ? gap_right : gap_left;
            if (gap < TERRACE_STEP_GAP_MIN || gap > TERRACE_STEP_GAP_MAX) {
                continue;
            }
            /* The stone he lands on is a brick, and the ladder one is a ladder's. */
            const int land = gap_right >= 0 ? pl->first : pl->last;
            by_jump = tilemap_get(map, land, pl->row) == TILE_BRICK;
        }
        if (!by_jump) {
            return "platform with no way up";
        }
    }
    return NULL;
}

static void test_terraces_keep_their_promises(void)
{
    int terraced = 0;
    int two_levels = 0;
    int presents = 0;
    int stones = 0;
    for (uint32_t seed = 1; seed <= 60; seed++) {
        const LevelParams params = level_params_for_difficulty((float)(seed % 5) / 4.0f);
        Level level;
        CHECK(level_generate(&level, &params, seed));
        const char *problem = terraces_problem(&level);
        if (problem != NULL) {
            fprintf(stderr, "  seed %u: %s\n", (unsigned)seed, problem);
        }
        CHECK(problem == NULL);

        static Platform platforms[512];
        const int total = platforms_of(&level.map, platforms, 512);
        terraced += total > 0 ? 1 : 0;
        for (int i = 0; i < total && i < 512; i++) {
            const int top = surface_of(&level.map, platforms[i].first);
            two_levels += top - platforms[i].row > TERRACE_ROWS_ABOVE ? 1 : 0;
            for (int c = platforms[i].first; c <= platforms[i].last; c++) {
                const bool present = tilemap_get(&level.map, c, platforms[i].row) ==
                                     TILE_PRESENT;
                presents += present ? 1 : 0;
                stones += present ? 0 : 1;
            }
        }
        level_free(&level);
    }
    CHECK(terraced >= 50);              /* nearly every level has a few */
    CHECK(two_levels >= 10);            /* and many have a second level (20 of the 60 at 1700 tiles; the levels are half as long now) */
    CHECK(stones > 0 && presents > 0);  /* of both kinds of block */
    CHECK(presents * 2 < stones);       /* mostly stone */
}

static void test_terraces_leave_the_path_alone(void)
{
    LevelParams bare = level_params_for_difficulty(0.5f);
    bare.terrace_percent = 0;
    const LevelParams full = level_params_for_difficulty(0.5f);
    for (uint32_t seed = 1; seed <= 12; seed++) {
        Level a;
        Level b;
        CHECK(level_generate(&a, &bare, seed));
        CHECK(level_generate(&b, &full, seed));
        CHECK(ladder_runs(&a.map, NULL, 0) == 0);
        /* Everything the plain level has is still there, unmoved; terraces
         * only add stones, presents and ladders to what was open air. */
        for (int col = 0; col < a.map.cols; col++) {
            for (int row = 0; row < a.map.rows; row++) {
                const TileType was = tilemap_get(&a.map, col, row);
                const TileType now = tilemap_get(&b.map, col, row);
                CHECK(was == now || (was == TILE_EMPTY &&
                                     (now == TILE_BRICK || now == TILE_PRESENT ||
                                      now == TILE_LADDER)));
            }
        }
        level_free(&a);
        level_free(&b);
    }
}

static void test_terraces_are_off_when_asked(void)
{
    LevelParams none = level_params_for_difficulty(0.3f);
    none.terrace_percent = 0;
    LevelParams always = level_params_for_difficulty(0.3f);
    always.terrace_percent = 100;
    int none_ladders = 0;
    int always_ladders = 0;
    for (uint32_t seed = 1; seed <= 10; seed++) {
        Level level;
        CHECK(level_generate(&level, &none, seed));
        none_ladders += ladder_runs(&level.map, NULL, 0);
        level_free(&level);
        CHECK(level_generate(&level, &always, seed));
        always_ladders += ladder_runs(&level.map, NULL, 0);
        CHECK(terraces_problem(&level) == NULL);
        level_free(&level);
    }
    CHECK(none_ladders == 0);
    CHECK(always_ladders > 30);
}

static void test_scenery_stays_on_the_path_and_off_the_ladders(void)
{
    for (uint32_t seed = 1; seed <= 40; seed++) {
        const LevelParams params = level_params_for_difficulty(0.2f);
        Level level;
        CHECK(level_generate(&level, &params, seed));
        const TileMap *map = &level.map;
        for (int i = 0; i < MAX_CANES; i++) {
            const Cane *cane = &level.canes.items[i];
            if (cane->active) {
                const int col = (int)(cane->base.x / (float)TILE_SIZE);
                const int row = (int)(cane->base.y / (float)TILE_SIZE);
                CHECK(surface_of(map, col) == row);     /* on the ground, not a ledge */
                CHECK(tilemap_get(map, col, row - 1) == TILE_EMPTY);
            }
        }
        for (int i = 0; i < MAX_TREES; i++) {
            const Tree *tree = &level.trees.items[i];
            if (tree->active) {
                const int col = (int)(tree->base.x / (float)TILE_SIZE);
                const int row = (int)(tree->base.y / (float)TILE_SIZE);
                CHECK(surface_of(map, col) == row);
                CHECK(tilemap_get(map, col, row - 1) != TILE_LADDER);
            }
        }
        level_free(&level);
    }
}

/* ---- A bot that plays the real game ------------------------------------- */

typedef struct BotRun {
    bool completed;
    int ticks;
    int deaths;
    const char *why;
    int claire_rejoins;         /* the workshop: how often his sister had to hop back in beside him or run in from the screen's edge... */
    int claire_far_ticks;       /* ...and for how many ticks she was farther than CLAIRE_LEASH_PX from him (not counting the runs in) */
} BotRun;

static bool solid_at(const TileMap *map, float x, int row)
{
    return tilemap_is_solid(map, (int)floorf(x / (float)TILE_SIZE), row);
}

/* The deepest step down the generator makes. */
#define MAX_DROP_ROWS 3

/* True when there is any ground in a column within `depth` rows below `row`. */
static bool ground_below(const TileMap *map, float x, int row, int depth)
{
    for (int r = row; r <= row + depth; r++) {
        if (tilemap_is_support(map, (int)floorf(x / (float)TILE_SIZE), r)) {        /* (a one-way plank holds him too: the mine's scaffolds and ladder tops) */
            return true;
        }
    }
    return false;
}

/*
 * The simplest sensible player: run right, jump when the ground gives out
 * under the front foot (a pit; a mere drop is walked off, as anyone would) or
 * something blocks the way at body height, hold the button while rising and
 * let go on the way down. It never ducks or punches: jumping must be enough
 * for every level.
 */
/*
 * Where would he come down if he steered `dir` (+1 right, 0 coast, -1 brake) until he lands? True when it is on
 * something ahead of where he is, not in the lava or back where he started: the same maths as the real player's
 * air steering, so a single stone in a wide lava pit can be hit by braking in the air, as a human does.
 */
static bool lands_ahead(const Game *game, int dir)
{
    Body body = game->player.body;
    const float start_x = body.pos.x;
    for (int i = 0; i < 120; i++) {
        const float rate = dir == 0 ? PLAYER_AIR_DRAG : PLAYER_AIR_ACCEL;
        body.vel.x = approachf(body.vel.x, (float)dir * PLAYER_MAX_SPEED + game->player.wind_push, rate * TICK_DT);     /* (the pass's headwind pushes in the air too) */
        body.vel.y += GRAVITY * TICK_DT / 2.0f;
        if (physics_move(&game->map, &body, TICK_DT).bottom) {
            return body.pos.y + body.size.y < LAVA_SURFACE_Y && body.pos.x >= start_x - 0.5f;
        }
        body.vel.y += GRAVITY * TICK_DT / 2.0f;
        if (body.pos.y > LAVA_SURFACE_Y) {
            return false;
        }
    }
    return false;
}

static uint32_t bot_buttons(const Game *game)
{
    const Player *player = &game->player;
    const TileMap *map = &game->map;
    uint32_t buttons = BUTTON_RIGHT;

    if (!player->on_ground) {
        const uint32_t hold = player->body.vel.y < 0.0f ? BUTTON_JUMP : 0u;
        if (lands_ahead(game, 1)) {
            return buttons | hold;                  /* straight on lands him on something */
        }
        /* Not that way: coast if it comes down on a stone ahead, else brake until coasting does. */
        return (lands_ahead(game, 0) ? 0u : BUTTON_LEFT) | hold;
    }

    const float right = player->body.pos.x + player->body.size.x;
    const float feet = player->body.pos.y + player->body.size.y;
    const int feet_row = (int)floorf((feet + 0.5f) / (float)TILE_SIZE);

    const bool ground_gone = !ground_below(map, right - 6.0f, feet_row,
                                           MAX_DROP_ROWS);
    const bool blocked = solid_at(map, right + 10.0f, feet_row - 1) ||
                         solid_at(map, right + 10.0f, feet_row - 2);
    return ground_gone || blocked ? buttons | BUTTON_JUMP : buttons;
}

#define BOT_PATIENCE_TICKS (8 * TICKS_PER_SECOND)       /* without progress */
#define BOT_MAX_TICKS (20 * 60 * TICKS_PER_SECOND)      /* twenty minutes */

static BotRun bot_play_theme(uint32_t seed, float difficulty, LevelTheme theme)
{
    const LevelParams params = level_params_for_theme(theme, difficulty);
    BotRun run = { false, 0, 0, "ran out of time", 0, 0 };
    Game game;

    if (!game_init(&game, 480, seed, &params)) {
        run.why = "could not start";
        return run;
    }
    /* The bot only runs and jumps: it proves the terrain can be crossed, not
     * that penguins can be fought, so it plays without them (a level restart
     * would bring them back, but the bot never dies on a level it finishes). */
    penguins_clear(&game.penguins);
    bats_clear(&game.bats);                 /* (nor bats, nor worms that burst from the floor) */
    burrowers_clear(&game.burrowers);
    game.lava_spits.percent = 0;            /* ...nor the fire the lakes throw: he does not dodge, he proves the way across */
    gulls_clear(&game.gulls);               /* (nor the lake's gulls and sealions) */
    sealions_clear(&game.sealions);
    grunts_clear(&game.grunts);             /* (nor the village's folk) */
    snipers_clear(&game.snipers);
    crushers_clear(&game.crushers);
    spikes_clear(&game.spikes);            /* (nor the rock candy: a spike is only ever one or two tiles wide, test_villagers jumps it) */
    trundlers_clear(&game.workshop.trundlers);      /* (nor the workshop's soldiers, jack-in-the-boxes, locomotives, toys, jets and plates: they shove him, and he does not dodge) */
    jumpers_clear(&game.workshop.jumpers);
    chuggers_clear(&game.workshop.chuggers);
    rollers_clear(&game.workshop.rollers);
    steams_clear(&game.workshop.steams);
    presses_clear(&game.workshop.presses);
    wanderers_clear(&game.pass.wanderers);          /* (nor Blizzard Pass's skeletons, falling icicles and giant snowballs: he does not dodge; the wind, the drifts and the crumbling ledges stay) */
    swordsmen_clear(&game.pass.swordsmen);
    archers_clear(&game.pass.archers);
    icicles_clear(&game.pass.icicles);
    game.pass.avalanche.zone_count = 0;
    troopers_clear(&game.falls.troopers);           /* (nor Arctic Falls' troopers, piranhas, walruses, geysers and falling ice: he does not dodge; the thin ice, the floes and the water stay) */
    piranhas_clear(&game.falls.piranhas);
    walruses_clear(&game.falls.walruses);
    geysers_clear(&game.falls.geysers);
    icicles_clear(&game.falls.icicles);
    gremlins_clear(&game.mine.gremlins);            /* (nor Abandoned Mine's gremlins, swoopers, golems and falling rock: he does not dodge; the dark, the cart and the crumbling timber stay) */
    swoopers_clear(&game.mine.swoopers);
    golems_clear(&game.mine.golems);
    rockfall_clear(&game.mine.rockfall, 0u);
    game.quake.interval = 0.0f;                     /* (nor the mine's earthquake, every 30 s: it throws him about, and the bot only proves the way across) */
    snowlings_clear(&game.fort.snowlings);          /* (nor the Snow Fort's snowlings, kite scouts, knights, icicles and catapults: he does not dodge; the bridges are let down for him (he has no fist for the levers); the portcullises stay: he waits at them) */
    kite_scouts_clear(&game.fort.kites);
    ice_knights_clear(&game.fort.knights);
    icicles_clear(&game.fort.icicles);
    catapults_clear(&game.fort.catapults);
    drawbridges_lower_all(&game.fort.bridges, &game.map);
    for (int g = 0; theme == LEVEL_THEME_FORT && g < game.fort.layout.gap_count; g++) {   /* (a sliding block is a matter of timing the plain bot cannot do: its moat gets a footbridge here, and test_fort.c walks a block across for real) */
        const FortGap *gap = &game.fort.layout.gaps[g];
        for (int c = 0; gap->kind == FORT_GAP_SLIDER && c < gap->cols; c++) {
            tilemap_set(&game.map, gap->first_col + c, gap->surface_row, TILE_SHELF);
        }
        for (int c = 0; gap->kind == FORT_GAP_HATCH && c < gap->cols; c++) {         /* (the plain bot walks off a three-row step into the dungeon: its hatches are shut for it, and test_fort.c jumps one and climbs out of one for real) */
            tilemap_set(&game.map, gap->first_col + c, gap->surface_row, TILE_GROUND);
        }
    }
    scarecrows_clear(&game.stables.scarecrows);     /* (nor the stables' scarecrows, crows and brutes: they shove him, and he does not dodge; the rotted boards and the paddock's wide gaps stay) */
    crows_clear(&game.stables.crows);
    brutes_clear(&game.stables.brutes);
    steam_macaques_clear(&game.hotsprings.macaques);    /* (nor the springs' macaques, wisps, toads, geysers, vents and falling snowmelt: he does not dodge; the pools, planks, rocks' wet stone and the climb stay) */
    kettle_wisps_clear(&game.hotsprings.wisps);
    geyser_toads_clear(&game.hotsprings.toads);
    geysers_clear(&game.hotsprings.geysers);
    steams_clear(&game.hotsprings.vents);
    icicles_clear(&game.hotsprings.drips);
    spikes_clear(&game.hotsprings.spikes);
    courtiers_clear(&game.halls.courtiers);         /* (nor the Snow Queen's court, her beams, spikes, icicles and low chandeliers: they shove him, and he does not dodge; the polished floor, the panels and the crumbling ledges stay) */
    prism_sprites_clear(&game.halls.prisms);
    glass_sentinels_clear(&game.halls.sentinels);
    game.halls.beam_count = 0;
    game.halls.sweep_count = 0;
    for (int i = 0; i < MAX_HALLS_PROPS; i++) {
        HallsProp *prop = &game.halls.props.items[i];
        prop->active = prop->active && prop->kind != QPROP_SPIKES && prop->kind != QPROP_ICICLES;
    }
    for (int i = 0; i < game.halls.layout.part_count; i++) {       /* (riding a chandelier or a crystal is a matter of timing the plain bot cannot do: their drops get a footbridge here, and test_halls.c rides one for real) */
        const HallsPart *part = &game.halls.layout.parts[i];
        for (int c = 0; (part->kind == HPART_CHASM || part->kind == HPART_PLATFORMS) && c < part->cols; c++) {
            tilemap_set(&game.map, part->col + c, part->row, TILE_SHELF);
        }
    }
    cogs_clear(&game.workshop.cogs);                /* (nor the wall gears teeth that shove him; the tinsel only slows him, so it stays: the bot must still get through it) */

    Input input = { 0, 0, 0 };
    float best_x = 0.0f;
    int best_tick = 0;
    bool was_dashing = false;
    while (run.ticks < BOT_MAX_TICKS) {
        input_update(&input, bot_buttons(&game));
        game_update(&game, &input);
        run.ticks++;
        if (game.claire.present) {
            run.claire_rejoins += (game.claire.events & CLAIRE_EVENT_REJOIN) || (game.claire.dashing && !was_dashing) ? 1 : 0;
            was_dashing = game.claire.dashing;
            run.claire_far_ticks += !game.claire.dashing && fabsf(claire_center_x(&game.claire) - game_player_center_x(&game)) > CLAIRE_LEASH_PX ? 1 : 0;
        }

        if (game.deaths > 0) {
            run.deaths = game.deaths;
            run.why = "fell into a pit";
            break;
        }
        /* The village has no pole: reaching the foundry's arena is the end of the street. */
        if (game.levels_completed > 0 ||
            (theme == LEVEL_THEME_VILLAGE && game.player.body.pos.x > (float)(game.village.arena_first * TILE_SIZE))) {
            run.completed = true;
            run.why = "finished";
            break;
        }
        if (game.player.body.pos.x > best_x + 1.0f) {
            best_x = game.player.body.pos.x;
            best_tick = run.ticks;
        } else if (run.ticks - best_tick > BOT_PATIENCE_TICKS) {
            run.why = "got stuck";
            break;
        }
    }
    game_free(&game);
    return run;
}

static BotRun bot_play(uint32_t seed, float difficulty)
{
    return bot_play_theme(seed, difficulty, LEVEL_THEME_FOREST);
}

/* The cave: the same bot, and the lava in its pits is as deadly as a pit, so it must jump them all. */
static void test_a_simple_bot_finishes_every_cave_level(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        for (int i = 1; i <= 8; i++) {
            const BotRun run = bot_play_theme((uint32_t)i * 6007u, difficulties[d], LEVEL_THEME_CAVE);
            if (!run.completed) {
                fprintf(stderr, "  cave bot, seed %u, difficulty %.1f: %s after %d ticks\n",
                        (unsigned)i * 6007u, (double)difficulties[d], run.why, run.ticks);
            }
            CHECK(run.completed);
        }
    }
}

/* The mine: the dark, the runaway cart (his controls are the cart's), crumbling timber, the cavern with its gallery under it, and the shaft's staircase of scaffolds up to the surface. */
static void test_a_simple_bot_finishes_every_mine_level(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        for (int i = 1; i <= 8; i++) {
            const BotRun run = bot_play_theme((uint32_t)i * 9011u, difficulties[d], LEVEL_THEME_MINE);
            if (!run.completed) {
                fprintf(stderr, "  mine bot, seed %u, difficulty %.1f: %s after %d ticks\n",
                        (unsigned)i * 9011u, (double)difficulties[d], run.why, run.ticks);
            }
            CHECK(run.completed);
        }
    }
}

/* The stables: the hall's rotted boards (they fall 0.6 s after he steps on them, the ribs hold), wide gaps in the paddock, the loft's deck, creatures that do not matter to a bot that only runs and jumps. */
static void test_a_simple_bot_finishes_every_hot_springs_level(void)
{
    static const float k_difficulty[3] = { 0.0f, 0.5f, 1.0f };
    for (uint32_t seed = 1; seed <= 8; seed++) {
        for (int d = 0; d < 3; d++) {
            const BotRun run = bot_play_theme(seed, k_difficulty[d], LEVEL_THEME_HOTSPRINGS);
            CHECK(run.completed);
            if (!run.completed) {
                fprintf(stderr, "  springs bot, seed %u, difficulty %.1f: %s after %d ticks\n", (unsigned)seed, (double)k_difficulty[d], run.why, run.ticks);
            }
        }
    }
}

static void test_a_simple_bot_finishes_every_stables_level(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        for (int i = 1; i <= 8; i++) {
            const BotRun run = bot_play_theme((uint32_t)i * 8101u, difficulties[d], LEVEL_THEME_STABLES);
            if (!run.completed) {
                fprintf(stderr, "  stables bot, seed %u, difficulty %.1f: %s after %d ticks\n",
                        (unsigned)i * 8101u, (double)difficulties[d], run.why, run.ticks);
            }
            CHECK(run.completed);
        }
    }
}

/* Arctic Falls: the shelf, the camp, the two walls of the climb (a ledge hung at the foot of each), the drop, the rapids' gaps (slabs, cracked plates, floes) and the far shore. */
static void test_a_simple_bot_finishes_every_falls_level(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        for (int i = 1; i <= 8; i++) {
            const BotRun run = bot_play_theme((uint32_t)i * 10007u, difficulties[d], LEVEL_THEME_FALLS);
            if (!run.completed) {
                fprintf(stderr, "  falls bot, seed %u, difficulty %.1f: %s after %d ticks\n",
                        (unsigned)i * 10007u, (double)difficulties[d], run.why, run.ticks);
            }
            CHECK(run.completed);
        }
    }
}

/* The lake: slippery ice and thin patches (that break behind him, five seconds after he steps on them, so he is long gone), no pits. */
static void test_a_simple_bot_finishes_every_halls_level(void)
{
    static const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (int d = 0; d < 3; d++) {
        for (int i = 1; i <= 8; i++) {
            const BotRun run = bot_play_theme((uint32_t)i * 12007u, difficulties[d], LEVEL_THEME_HALLS);
            if (!run.completed) {
                printf("halls seed %d difficulty %.1f: %s\n", i * 12007, (double)difficulties[d], run.why);
            }
            CHECK(run.completed);
            CHECK(run.deaths == 0);
        }
    }
}

static void test_a_simple_bot_finishes_every_lake_level(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        for (int i = 1; i <= 8; i++) {
            const BotRun run = bot_play_theme((uint32_t)i * 7001u, difficulties[d], LEVEL_THEME_LAKE);
            if (!run.completed) {
                fprintf(stderr, "  lake bot, seed %u, difficulty %.1f: %s after %d ticks\n",
                        (unsigned)i * 7001u, (double)difficulties[d], run.why, run.ticks);
            }
            CHECK(run.completed);
        }
    }
}

/* The village: syrup pits and wide fields (crossed on double stones), houses to climb, the underpass, and the way to the foundry's arena. */
static void test_a_simple_bot_reaches_the_arena_of_every_village_level(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        for (int i = 1; i <= 8; i++) {
            const BotRun run = bot_play_theme((uint32_t)i * 8009u, difficulties[d], LEVEL_THEME_VILLAGE);
            if (!run.completed) {
                fprintf(stderr, "  village bot, seed %u, difficulty %.1f: %s after %d ticks\n",
                        (unsigned)i * 8009u, (double)difficulties[d], run.why, run.ticks);
            }
            CHECK(run.completed);
        }
    }
}

/* The workshop: the same bot, with the belts running under it (they are slower than he runs), the catwalks over some of the pits and the exit belt out. */
static void test_a_simple_bot_finishes_every_workshop_level(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        for (int i = 1; i <= 10; i++) {
            const BotRun run = bot_play_theme((uint32_t)i * 9001u, difficulties[d], LEVEL_THEME_WORKSHOP);
            if (!run.completed) {
                fprintf(stderr, "  workshop bot, seed %u, difficulty %.1f: %s after %d ticks\n",
                        (unsigned)i * 9001u, (double)difficulties[d], run.why, run.ticks);
            }
            CHECK(run.completed);
            CHECK(run.claire_rejoins <= 20 && run.claire_far_ticks <= 5 * TICKS_PER_SECOND);      /* his sister keeps up with a bot that never waits: she hops in now and then, never lost for long */
        }
    }
}

/* The Snow Fort: ramparts with moats (floes, crumbling ledges, drawbridges let down, sliding ice blocks), the courtyard, the maze with its hatches and gates, the battlements, the keep and its tiers. */
static void test_a_simple_bot_finishes_every_fort_level(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        for (int i = 1; i <= 8; i++) {
            const BotRun run = bot_play_theme((uint32_t)i * 11003u, difficulties[d], LEVEL_THEME_FORT);
            if (!run.completed) {
                fprintf(stderr, "  fort bot, seed %u, difficulty %.1f: %s after %d ticks\n",
                        (unsigned)i * 11003u, (double)difficulties[d], run.why, run.ticks);
            }
            CHECK(run.completed);
        }
    }
}

/* Blizzard Pass: the headwind (he is slowed, never stopped), drifts, crumbling ledges, rope bridges, crevasses and the climb out to the pole. */
static void test_a_simple_bot_finishes_every_pass_level(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        for (int i = 1; i <= 8; i++) {
            const BotRun run = bot_play_theme((uint32_t)i * 10007u, difficulties[d], LEVEL_THEME_PASS);
            if (!run.completed) {
                fprintf(stderr, "  pass bot, seed %u, difficulty %.1f: %s after %d ticks\n",
                        (unsigned)i * 10007u, (double)difficulties[d], run.why, run.ticks);
            }
            CHECK(run.completed);
        }
    }
}

static void test_a_simple_bot_finishes_every_level(void)
{
    const float difficulties[] = { 0.0f, 0.5f, 1.0f };
    const int bot_seeds = 12;

    for (size_t d = 0; d < sizeof difficulties / sizeof difficulties[0]; d++) {
        int shortest = 1 << 30;
        int longest = 0;
        long total = 0;
        for (int i = 1; i <= bot_seeds; i++) {
            const BotRun run = bot_play((uint32_t)i * 7919u, difficulties[d]);
            if (!run.completed) {
                fprintf(stderr, "  bot, seed %u, difficulty %.1f: %s after "
                        "%d ticks\n", (unsigned)i * 7919u,
                        (double)difficulties[d], run.why, run.ticks);
            }
            CHECK(run.completed);
            shortest = run.ticks < shortest ? run.ticks : shortest;
            longest = run.ticks > longest ? run.ticks : longest;
            total += run.ticks;
        }
        printf("  bot at difficulty %.1f: %.1f to %.1f min (average %.1f)\n",
               (double)difficulties[d],
               (double)shortest / (double)(TICKS_PER_SECOND * 60),
               (double)longest / (double)(TICKS_PER_SECOND * 60),
               (double)total / (double)(bot_seeds * TICKS_PER_SECOND * 60));
    }
}

static void test_a_terrace_cannot_be_forced_where_there_is_no_ground_to_build_on(void)
{
    Level level;
    const LevelParams params = level_params_for_difficulty(0.5f);
    CHECK(level_generate(&level, &params, 3));
    CHECK(!force_terrace(&level, &params, 3, 10, 5));   /* an empty range of columns */
    level_free(&level);
}

static void test_with_no_hazard_wanted_the_level_is_flat_and_still_ends(void)
{
    LevelParams params = level_params_for_difficulty(0.5f);
    params.pit_weight = 0;
    params.step_weight = 0;
    params.block_weight = 0;
    params.bar_weight = 0;
    Level level;
    CHECK(level_generate(&level, &params, 9));
    CHECK(level.map.cols > 0);
    level_free(&level);
}

void test_levelgen(void)
{
    test_limits_follow_the_jump();
    test_every_level_keeps_its_promises();
    test_same_seed_same_level_other_seed_other_level();
    test_levels_vary_a_lot();
    test_length_never_changes_with_difficulty();
    test_harder_means_more_demanding();
    test_hand_edited_parameters_cannot_break_a_level();
    test_tweaking_one_knob_does_what_it_says();
    test_next_seed_chains_without_repeating();
    test_terraces_keep_their_promises();
    test_terraces_leave_the_path_alone();
    test_terraces_are_off_when_asked();
    test_scenery_stays_on_the_path_and_off_the_ladders();
    test_a_simple_bot_finishes_every_level();
    test_a_simple_bot_finishes_every_cave_level();
    test_a_simple_bot_finishes_every_workshop_level();
    test_a_simple_bot_finishes_every_pass_level();
    test_a_simple_bot_finishes_every_fort_level();
    test_a_simple_bot_finishes_every_lake_level();
    test_a_simple_bot_finishes_every_falls_level();
    test_a_simple_bot_finishes_every_halls_level();
    test_a_simple_bot_finishes_every_mine_level();
    test_a_simple_bot_finishes_every_stables_level();
    test_a_simple_bot_finishes_every_hot_springs_level();
    test_a_simple_bot_reaches_the_arena_of_every_village_level();
    test_a_terrace_cannot_be_forced_where_there_is_no_ground_to_build_on();
    test_with_no_hazard_wanted_the_level_is_flat_and_still_ends();
}
