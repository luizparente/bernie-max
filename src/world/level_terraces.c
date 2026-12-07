/*
 * level_terraces.[ch] - Terraces: stone-brick ledges above the path, a ladder
 *   beside each and a snowman on every platform.
 */
#include "world/level_terraces.h"

#include "core/config.h"
#include "core/mathutil.h"
#include "world/level_builder.h"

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
                          mini(TERRACE_MAX_COLS, room - 1));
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
                              mini(TERRACE_MAX_COLS, room - 1));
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

void carve_terraces(Level *level, const LevelParams *p, uint32_t seed)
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

bool force_terrace(Level *level, const LevelParams *p, uint32_t seed,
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
