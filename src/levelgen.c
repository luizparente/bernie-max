#include "levelgen.h"

#include <math.h>
#include <string.h>

#include "config.h"
#include "mathutil.h"
#include "rng.h"
#include "tuning.h"

/* ---- Layout constants --------------------------------------------------- */

#define LEVEL_ROWS          (SCREEN_H / TILE_SIZE)
#define BASE_SURFACE_ROW    (LEVEL_ROWS - 2)    /* first ground row at rest */
#define MAX_ELEVATION_ROWS  3       /* keeps hazards and the pole on screen */
#define MIN_LENGTH_COLS     48
#define MAX_LENGTH_COLS     8192
#define MIN_START_COLS      6
#define MIN_FINISH_COLS     8
#define MAX_FLAT_COLS       64
#define MAX_WEIGHT          1000
#define MAX_BLOCK_COLS      8
#define MAX_BAR_COLS        8
#define SPAWN_COL           3
#define GOAL_FROM_END_COLS  6       /* the pole stands this far from the end */

/* Floating bricks sit 3 tiles above the ground: a standing Bernie walks under
 * them and a jump reaches them. They stay this many tiles clear of both ends
 * of a flat stretch, so no jump that starts or lands at a hazard can bump
 * one. */
#define OVERHEAD_ROWS_ABOVE 3
#define OVERHEAD_MARGIN     6
#define OVERHEAD_MIN_COLS   2
#define OVERHEAD_MAX_COLS   5
#define OVERHEAD_PRESENT_PERCENT 50

/* A bar leaves exactly one tile of headroom: enough to duck under, too low to
 * walk under. */
#define BAR_ROWS_ABOVE      2

/* ---- Limits from the physics of the jump -------------------------------- */

/* Adding a hair before floor/ceil keeps float noise from costing a tile. */
#define TILE_ROUNDING_SLACK 0.01f

/* A full-height jump from flat ground to flat ground keeps Bernie airborne this
 * long, covering this much ground at top speed. */
#define JUMP_AIR_TIME   (2.0f * PLAYER_JUMP_APEX_TIME)
#define JUMP_TRAVEL_PX  (PLAYER_MAX_SPEED * JUMP_AIR_TIME)

/* He can take off with his body hanging this far over the lip (the floor holds
 * him while any of him is on it), but a pit sized to that exact limit would
 * demand pixel-perfect timing. This much of it is kept in reserve. */
#define PIT_TIMING_RESERVE_PX 18.0f

/* Only this share of the jump height counts when judging what he can climb. */
#define CLIMB_SAFETY 0.8f

int level_limit_pit_cols(void)
{
    const float reach = JUMP_TRAVEL_PX + PLAYER_WIDTH - PIT_TIMING_RESERVE_PX;
    return (int)floorf(reach / (float)TILE_SIZE + TILE_ROUNDING_SLACK);
}

int level_limit_climb_rows(void)
{
    const float height = PLAYER_JUMP_HEIGHT * CLIMB_SAFETY;
    return (int)floorf(height / (float)TILE_SIZE + TILE_ROUNDING_SLACK);
}

int level_limit_recovery_cols(void)
{
    return (int)ceilf(JUMP_TRAVEL_PX / (float)TILE_SIZE - TILE_ROUNDING_SLACK);
}

/* ---- Parameters --------------------------------------------------------- */

static int clamp_int(int value, int low, int high)
{
    return value < low ? low : (value > high ? high : value);
}

static int lerp_int(int from, int to, float t)
{
    return from + (int)lroundf((float)(to - from) * t);
}

LevelParams level_params_for_difficulty(float difficulty)
{
    const float t = clampf(difficulty, 0.0f, 1.0f);

    /* Each pair is { gentle, demanding }. */
    const LevelParams params = {
        .length_cols           = LEVEL_LENGTH_COLS,
        .start_cols            = 10,
        .finish_cols           = 12,
        .flat_min_cols         = lerp_int(9, 5, t),
        .flat_max_cols         = lerp_int(18, 11, t),
        .pit_weight            = lerp_int(3, 5, t),
        .step_weight           = 3,
        .block_weight          = lerp_int(3, 4, t),
        .bar_weight            = lerp_int(2, 3, t),
        .pit_min_cols          = lerp_int(1, 2, t),
        .pit_max_cols          = lerp_int(2, 4, t),
        .step_max_rows         = lerp_int(1, 2, t),
        .max_elevation_rows    = lerp_int(2, 3, t),
        .block_max_rows        = lerp_int(1, 2, t),
        .block_max_cols        = lerp_int(2, 3, t),
        .block_present_percent = lerp_int(60, 25, t),
        .bar_min_cols          = lerp_int(2, 3, t),
        .bar_max_cols          = lerp_int(3, 4, t),
        .overhead_percent      = lerp_int(70, 40, t),
        .terrace_percent       = lerp_int(32, 22, t),
        .snowman_activate_percent = SNOWMAN_ACTIVATE_PERCENT,
        .snowman_late_percent     = SNOWMAN_LATE_PERCENT,
        .snowman_contact_percent  = SNOWMAN_CONTACT_PERCENT,
        .snowman_mirrored_percent = SNOWMAN_MIRRORED_PERCENT,
    };
    return params;
}

void level_params_sanitize(LevelParams *p)
{
    p->length_cols = clamp_int(p->length_cols, MIN_LENGTH_COLS,
                               MAX_LENGTH_COLS);
    p->start_cols = clamp_int(p->start_cols, MIN_START_COLS,
                              p->length_cols / 4);
    p->finish_cols = clamp_int(p->finish_cols, MIN_FINISH_COLS,
                               p->length_cols / 4);

    p->flat_min_cols = clamp_int(p->flat_min_cols, level_limit_recovery_cols(),
                                 MAX_FLAT_COLS);
    p->flat_max_cols = clamp_int(p->flat_max_cols, p->flat_min_cols,
                                 MAX_FLAT_COLS);

    p->pit_weight = clamp_int(p->pit_weight, 0, MAX_WEIGHT);
    p->step_weight = clamp_int(p->step_weight, 0, MAX_WEIGHT);
    p->block_weight = clamp_int(p->block_weight, 0, MAX_WEIGHT);
    p->bar_weight = clamp_int(p->bar_weight, 0, MAX_WEIGHT);

    p->pit_max_cols = clamp_int(p->pit_max_cols, 1, level_limit_pit_cols());
    p->pit_min_cols = clamp_int(p->pit_min_cols, 1, p->pit_max_cols);
    p->step_max_rows = clamp_int(p->step_max_rows, 0, level_limit_climb_rows());
    p->max_elevation_rows = clamp_int(p->max_elevation_rows, 0,
                                      MAX_ELEVATION_ROWS);
    p->block_max_rows = clamp_int(p->block_max_rows, 1,
                                  level_limit_climb_rows());
    p->block_max_cols = clamp_int(p->block_max_cols, 1, MAX_BLOCK_COLS);
    p->block_present_percent = clamp_int(p->block_present_percent, 0, 100);
    p->bar_max_cols = clamp_int(p->bar_max_cols, 1, MAX_BAR_COLS);
    p->bar_min_cols = clamp_int(p->bar_min_cols, 1, p->bar_max_cols);
    p->overhead_percent = clamp_int(p->overhead_percent, 0, 100);
    p->terrace_percent = clamp_int(p->terrace_percent, 0, 100);
    p->snowman_activate_percent = clamp_int(p->snowman_activate_percent, 0, 100);
    p->snowman_late_percent = clamp_int(p->snowman_late_percent, 0, 100);
    p->snowman_contact_percent = clamp_int(p->snowman_contact_percent, 0, 100);
    p->snowman_mirrored_percent = clamp_int(p->snowman_mirrored_percent, 0, 100);
}

/* ---- Building ----------------------------------------------------------- */

typedef enum HazardKind {
    HAZARD_PIT,
    HAZARD_STEP,
    HAZARD_BLOCK,
    HAZARD_BAR,
    HAZARD_KIND_COUNT,
    HAZARD_NONE = HAZARD_KIND_COUNT
} HazardKind;

typedef struct Hazard {
    HazardKind kind;
    int cols;           /* columns it occupies (0 for a step) */
    int rows;           /* block height */
    int delta;          /* step: change in elevation, up positive */
    TileType tile;      /* block material */
} Hazard;

typedef struct Builder {
    TileMap *map;
    const LevelParams *params;
    Rng rng;
    int col;            /* next column to fill */
    int elevation;      /* ground height above the base floor, in tiles */
} Builder;

static int surface_row(const Builder *b)
{
    return BASE_SURFACE_ROW - b->elevation;
}

static void put_ground_column(Builder *b, int col)
{
    for (int row = surface_row(b); row < LEVEL_ROWS; row++) {
        tilemap_set(b->map, col, row, TILE_GROUND);
    }
}

/* Floating bricks, with at least one present among them to bump open. */
static void place_overhead(Builder *b, int first_col, int count)
{
    const int row = surface_row(b) - OVERHEAD_ROWS_ABOVE;
    bool has_present = false;

    for (int i = 0; i < count; i++) {
        const bool present = rng_percent(&b->rng, OVERHEAD_PRESENT_PERCENT) ||
                             (i == count - 1 && !has_present);
        tilemap_set(b->map, first_col + i, row,
                    present ? TILE_PRESENT : TILE_BRICK);
        has_present = has_present || present;
    }
}

static int min_int(int a, int b)
{
    return a < b ? a : b;
}

static void emit_flat(Builder *b, int count, bool allow_overhead)
{
    const int first = b->col;

    for (int i = 0; i < count; i++) {
        put_ground_column(b, first + i);
    }
    if (allow_overhead && count >= 2 * OVERHEAD_MARGIN + OVERHEAD_MIN_COLS &&
        rng_percent(&b->rng, b->params->overhead_percent)) {
        const int most = count - 2 * OVERHEAD_MARGIN;
        const int n = rng_range(&b->rng, OVERHEAD_MIN_COLS,
                                min_int(most, OVERHEAD_MAX_COLS));
        place_overhead(b, first + rng_range(&b->rng, OVERHEAD_MARGIN,
                                            count - OVERHEAD_MARGIN - n), n);
    }
    b->col += count;
}

/* How far a step up or down may go from the current elevation. */
static int step_up_limit(const Builder *b)
{
    return min_int(b->params->step_max_rows,
                   b->params->max_elevation_rows - b->elevation);
}

static int step_down_limit(const Builder *b)
{
    return b->params->step_max_rows > 0 ? b->elevation : 0;
}

static int hazard_weight(const Builder *b, HazardKind kind)
{
    const LevelParams *p = b->params;

    switch (kind) {
    case HAZARD_PIT:
        /* Only on the base floor: that is where the pit's dark backdrop is. */
        return b->elevation == 0 ? p->pit_weight : 0;
    case HAZARD_STEP:
        return step_up_limit(b) > 0 || step_down_limit(b) > 0 ? p->step_weight
                                                              : 0;
    case HAZARD_BLOCK:
        return p->block_weight;
    case HAZARD_BAR:
        return p->bar_weight;
    default:
        return 0;
    }
}

static HazardKind pick_hazard_kind(Builder *b)
{
    int total = 0;
    for (int kind = 0; kind < HAZARD_KIND_COUNT; kind++) {
        total += hazard_weight(b, (HazardKind)kind);
    }
    if (total == 0) {
        return HAZARD_NONE;
    }

    int roll = rng_range(&b->rng, 0, total - 1);
    for (int kind = 0; kind < HAZARD_KIND_COUNT; kind++) {
        roll -= hazard_weight(b, (HazardKind)kind);
        if (roll < 0) {
            return (HazardKind)kind;
        }
    }
    return HAZARD_NONE;     /* unreachable: roll < total */
}

static Hazard plan_hazard(Builder *b)
{
    const LevelParams *p = b->params;
    Hazard h = { pick_hazard_kind(b), 0, 0, 0, TILE_EMPTY };

    switch (h.kind) {
    case HAZARD_PIT:
        h.cols = rng_range(&b->rng, p->pit_min_cols, p->pit_max_cols);
        break;
    case HAZARD_STEP: {
        const int up = step_up_limit(b);
        const int down = step_down_limit(b);
        const bool go_up = up > 0 && (down == 0 || rng_percent(&b->rng, 50));
        h.delta = go_up ? rng_range(&b->rng, 1, up)
                        : -rng_range(&b->rng, 1, down);
        break;
    }
    case HAZARD_BLOCK:
        h.cols = rng_range(&b->rng, 1, p->block_max_cols);
        h.rows = rng_range(&b->rng, 1, p->block_max_rows);
        h.tile = rng_percent(&b->rng, p->block_present_percent) ? TILE_PRESENT
                                                                : TILE_BRICK;
        break;
    case HAZARD_BAR:
        h.cols = rng_range(&b->rng, p->bar_min_cols, p->bar_max_cols);
        h.tile = TILE_BRICK;
        break;
    default:
        break;
    }
    return h;
}

static void emit_hazard(Builder *b, const Hazard *h)
{
    switch (h->kind) {
    case HAZARD_PIT:
        break;                              /* the floor simply stops */
    case HAZARD_STEP:
        b->elevation += h->delta;           /* the floor changes from here on */
        break;
    case HAZARD_BLOCK:
    case HAZARD_BAR:
        for (int i = 0; i < h->cols; i++) {
            put_ground_column(b, b->col + i);
            const int rows = h->kind == HAZARD_BLOCK ? h->rows : 1;
            const int top = h->kind == HAZARD_BLOCK
                ? surface_row(b) - h->rows
                : surface_row(b) - BAR_ROWS_ABOVE;
            for (int r = 0; r < rows; r++) {
                tilemap_set(b->map, b->col + i, top + r, h->tile);
            }
        }
        break;
    default:
        break;
    }
    b->col += h->cols;
}

/* ---- Terraces: upper levels and the ladders up to them ------------------ */

/* The first ground row of column `col`, or -1 (bricks and presents skipped). */
static int first_ground_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return row;
        }
    }
    return -1;
}

/* True when the `rows` tiles above row `row` of `col` are all open air. */
static bool air_above(const TileMap *map, int col, int row, int rows)
{
    for (int up = 1; up <= rows; up++) {
        if (row - up < 0 || tilemap_get(map, col, row - up) != TILE_EMPTY) {
            return false;
        }
    }
    return true;
}

/*
 * A row of stone bricks `count` wide at `row`, with presents among them. The
 * columns in `keep_a` and `keep_b` stay bricks: the one a ladder reaches
 * (so he can step off onto it) and the one he lands on from the level below
 * (so a head bump cannot break it away).
 */
static void put_stones(TileMap *map, Rng *rng, int first_col, int count,
                       int row, int keep_a, int keep_b, int present_percent)
{
    for (int c = first_col; c < first_col + count; c++) {
        const bool kept = c == keep_a || c == keep_b;
        tilemap_set(map, c, row,
                    !kept && rng_percent(rng, present_percent) ? TILE_PRESENT
                                                              : TILE_BRICK);
    }
}

/* A ladder in `col` from the tile above a platform (`top_row` - 1) down to
 * `bottom_row`, which stands on whatever is under it. */
static void put_ladder(TileMap *map, int col, int top_row, int bottom_row)
{
    for (int r = top_row - 1; r <= bottom_row; r++) {
        tilemap_set(map, col, r, TILE_LADDER);
    }
}

/*
 * One terrace in the usable columns [first, last] over ground `surface`: a row
 * of stones about five tiles up with its ladder beside one end, and perhaps a
 * second row of stones further along, TERRACE_STEP_ROWS higher, over a gap
 * Bernie jumps. The whole thing is placed at a random spot and mirrored at
 * random, so the ladder can be on either side.
 */
/* Rows a snowman needs above the stones it stands on, to fit under the top. */
static int snowman_rows(void)
{
    return (snowman_height() + TILE_SIZE - 1) / TILE_SIZE;
}

/*
 * A snowman on the stone at (col, row), the top of a platform: the stone is
 * made a brick (a present could be broken from under it), and the snowman
 * faces, wears its twigs and ties its scarf by chance, from a stream of its
 * own so the terraces never depend on it.
 */
static void put_snowman(TileMap *map, Rng *srng, SnowmanField *snowmen, int col,
                        int row, const LevelParams *p)
{
    tilemap_set(map, col, row, TILE_BRICK);
    const Vec2 base = { ((float)col + 0.5f) * (float)TILE_SIZE,
                        (float)(row * TILE_SIZE) + 1.0f };   /* sunk into the snow */
    const bool mirrored = rng_percent(srng, p->snowman_mirrored_percent);
    const int look = rng_range(srng, 0, SNOWMAN_LOOKS - 1);
    const int colour = rng_range(srng, 0, SNOWMAN_SCARF_COLOURS - 1);
    (void)snowmen_add(snowmen, base, mirrored, look, colour,
                      p->snowman_activate_percent, p->snowman_late_percent,
                      p->snowman_contact_percent);
}

static void build_terrace(TileMap *map, Rng *rng, Rng *srng,
                          SnowmanField *snowmen, const LevelParams *p, int first,
                          int last, int surface)
{
    const int room = last - first + 1;
    const int top = surface - TERRACE_ROWS_ABOVE;
    const int upper_row = top - TERRACE_STEP_ROWS;

    int count = rng_range(rng, TERRACE_MIN_COLS,
                          min_int(TERRACE_MAX_COLS, room - 1));
    int gap = 0;
    int upper = 0;
    /* A second level, if the stone row, the gap and it all fit with the ladder. */
    if (upper_row >= snowman_rows() && rng_percent(rng, TERRACE_SECOND_PERCENT)) {
        gap = rng_range(rng, TERRACE_STEP_GAP_MIN, TERRACE_STEP_GAP_MAX);
        upper = rng_range(rng, TERRACE_UPPER_MIN_COLS, TERRACE_UPPER_MAX_COLS);
        count = rng_range(rng, TERRACE_MIN_COLS, TERRACE_MAX_COLS - 3);
        if (1 + count + gap + upper > room) {
            gap = 0;
            upper = 0;
            count = rng_range(rng, TERRACE_MIN_COLS,
                              min_int(TERRACE_MAX_COLS, room - 1));
        }
    }
    const int span = 1 + count + (upper > 0 ? gap + upper : 0);
    const int start = first + rng_range(rng, 0, room - span);
    const bool mirrored = rng_percent(rng, 50);

    /* Laid out left to right as: ladder, stones, gap, upper stones; mirrored
     * means the other way round. */
    const int dir = mirrored ? -1 : 1;
    const int origin = mirrored ? start + span - 1 : start;
    const int ladder_col = origin;
    const int stones_first = mirrored ? origin - count : origin + 1;
    const int stones_near_ladder = mirrored ? origin - 1 : origin + 1;
    const int stones_far_end = mirrored ? stones_first : stones_first + count - 1;

    put_ladder(map, ladder_col, top, surface - 1);
    int upper_first = 0;
    int upper_land = -1;
    if (upper > 0) {
        const int upper_near = stones_far_end + dir * (gap + 1);
        upper_first = mirrored ? upper_near - upper + 1 : upper_near;
        upper_land = upper_near;
        put_stones(map, rng, upper_first, upper, upper_row, upper_land, -1,
                   TERRACE_UPPER_PRESENT_PERCENT);
        /* One stands on the upper stones too, not at either end (where he
         * lands, or where it would stand half in the air). */
        put_snowman(map, srng, snowmen,
                    rng_range(srng, upper_first + 1, upper_first + upper - 2),
                    upper_row, p);
    }
    put_stones(map, rng, stones_first, count, top, stones_near_ladder,
               stones_far_end, TERRACE_PRESENT_PERCENT);
    /* And on the first level, between the ladder's end and the jump's end. */
    put_snowman(map, srng, snowmen,
                rng_range(srng, stones_first + 1, stones_first + count - 2), top,
                p);
}

/*
 * Walks the finished layout for flat, clear stretches (the same ground level,
 * with open air up to the top of the first ledge) and, by chance, gives each
 * one a terrace. A stretch must leave TERRACE_MARGIN_COLS clear at both ends,
 * so nothing hangs over a hazard; a terrace never overlaps floating bricks.
 * Random from a stream of its own, so the layout below is the same with or
 * without it.
 */
static void carve_terraces(Level *level, const LevelParams *p, uint32_t seed)
{
    TileMap *map = &level->map;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x7E44ACE5u));
    Rng snow_rng;
    rng_seed(&snow_rng, rng_hash(seed ^ 0x5A0B7A11u));
    const int needed = TERRACE_ROWS_ABOVE;             /* clear rows */
    const int last_col = level->goal_col - TERRACE_EDGE_COLS;
    int col = SPAWN_COL + TERRACE_EDGE_COLS;

    while (col <= last_col) {
        const int surface = first_ground_row(map, col);
        if (surface < 0 || !air_above(map, col, surface, needed)) {
            col++;
            continue;
        }
        int end = col;
        while (end < last_col && first_ground_row(map, end + 1) == surface &&
               air_above(map, end + 1, surface, needed)) {
            end++;
        }
        const int first = col + TERRACE_MARGIN_COLS;
        const int last = end - TERRACE_MARGIN_COLS;
        if (last - first + 1 >= TERRACE_MIN_COLS + 1 &&
            surface - TERRACE_ROWS_ABOVE >= snowman_rows() &&
            rng_percent(&rng, p->terrace_percent)) {
            build_terrace(map, &rng, &snow_rng, &level->snowmen,
                          p, first, last, surface);
        }
        col = end + 1;
    }
}

/*
 * The boomerang is found beside a snowman, between BOOMERANG_FIRST_SHARE and
 * BOOMERANG_LAST_SHARE of the way through the level, and every level has it. When
 * chance (the terraces) left no snowman in that stretch with room beside it, a
 * terrace is built there: on one of the flat, clear stretches in it, picked at
 * random, from streams of their own so what chance did make is left alone. (Not
 * when terraces are switched off: then it is stuck in the snow instead.)
 * Returns false when no stretch in the range can take a terrace.
 */
static bool force_terrace(Level *level, const LevelParams *p, uint32_t seed,
                          int first_col, int last_col)
{
    enum { MAX_STRETCHES = 128 };
    struct { int first, last, surface; } stretches[MAX_STRETCHES];
    int count = 0;

    TileMap *map = &level->map;
    int col = first_col;
    while (col <= last_col && count < MAX_STRETCHES) {
        const int surface = first_ground_row(map, col);
        if (surface < 0 || !air_above(map, col, surface, TERRACE_ROWS_ABOVE)) {
            col++;
            continue;
        }
        int end = col;
        while (end < last_col && first_ground_row(map, end + 1) == surface &&
               air_above(map, end + 1, surface, TERRACE_ROWS_ABOVE)) {
            end++;
        }
        const int first = col + TERRACE_MARGIN_COLS;
        const int last = end - TERRACE_MARGIN_COLS;
        if (last - first + 1 >= TERRACE_MIN_COLS + 1 &&
            surface - TERRACE_ROWS_ABOVE >= snowman_rows()) {
            stretches[count].first = first;
            stretches[count].last = last;
            stretches[count].surface = surface;
            count++;
        }
        col = end + 1;
    }
    if (count == 0) {
        return false;
    }

    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0xF04CED11u));
    Rng snow_rng;
    rng_seed(&snow_rng, rng_hash(seed ^ 0x5A0B7A12u));
    const int pick = rng_range(&rng, 0, count - 1);
    build_terrace(map, &rng, &snow_rng, &level->snowmen, p, stretches[pick].first,
                  stretches[pick].last, stretches[pick].surface);
    return true;
}

/* Gives the level its boomerang: see force_terrace. */
static void place_boomerang(Level *level, const LevelParams *p, uint32_t seed)
{
    const int first = (int)((float)p->length_cols * BOOMERANG_FIRST_SHARE);
    const int last = (int)((float)p->length_cols * BOOMERANG_LAST_SHARE);

    if (boomerang_pickup_place_by_snowman(&level->boomerang, &level->map,
                                          &level->snowmen, seed, first, last)) {
        return;
    }
    /* (A level made with terraces switched off has no snowmen to put it by.) */
    if (p->terrace_percent > 0 && force_terrace(level, p, seed, first, last) &&
        boomerang_pickup_place_by_snowman(&level->boomerang, &level->map,
                                          &level->snowmen, seed, first, last)) {
        return;
    }
    /* No terrace fits anywhere in the stretch: it is stuck in the snow instead. */
    (void)boomerang_pickup_place(&level->boomerang, &level->map, seed, first, last);
}

bool level_generate(Level *level, const LevelParams *params, uint32_t seed)
{
    memset(level, 0, sizeof *level);

    LevelParams p = *params;
    level_params_sanitize(&p);
    if (!tilemap_init(&level->map, p.length_cols, LEVEL_ROWS)) {
        return false;
    }

    Builder b = { .map = &level->map, .params = &p };
    rng_seed(&b.rng, seed);

    emit_flat(&b, p.start_cols, false);

    /* Hazard, then flat ground; repeat while one more of each still fits
     * ahead of the finish run. */
    const int limit = p.length_cols - p.finish_cols;
    for (;;) {
        const Hazard h = plan_hazard(&b);
        if (h.kind == HAZARD_NONE ||
            b.col + h.cols + p.flat_min_cols > limit) {
            break;
        }
        emit_hazard(&b, &h);
        const int wanted = rng_range(&b.rng, p.flat_min_cols, p.flat_max_cols);
        emit_flat(&b, min_int(wanted, limit - b.col), true);
    }
    emit_flat(&b, p.length_cols - b.col, false);

    level->spawn = (Vec2){ ((float)SPAWN_COL + 0.5f) * (float)TILE_SIZE,
                           (float)(BASE_SURFACE_ROW * TILE_SIZE) };
    level->goal_col = p.length_cols - GOAL_FROM_END_COLS;
    level->goal_row = surface_row(&b);
    carve_terraces(level, &p, seed);
    place_boomerang(level, &p, seed);
    (void)canes_place(&level->canes, &level->map, seed,
                      SPAWN_COL + CANE_EDGE_MARGIN_COLS,
                      level->goal_col - CANE_EDGE_MARGIN_COLS);
    (void)trees_place(&level->trees, &level->map, seed,
                      SPAWN_COL + TREE_EDGE_START_COLS,
                      level->goal_col - TREE_EDGE_END_COLS);
    (void)enemies_place(&level->enemies, &level->map, seed,
                        SPAWN_COL + ENEMY_START_MARGIN_COLS,
                        level->goal_col - ENEMY_END_MARGIN_COLS);
    return true;
}

void level_free(Level *level)
{
    tilemap_free(&level->map);
}

uint32_t level_next_seed(uint32_t seed)
{
    return rng_hash(seed ^ 0xA5A5A5A5u);
}
