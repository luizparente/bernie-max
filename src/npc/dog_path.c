/*
 * dog_path.[ch] - The way Barney takes (see dog_path.h).
 */
#include "npc/dog_path.h"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#include "core/mathutil.h"
#include "core/tuning.h"

#define CELLS (DOG_PATH_COLS * DOG_PATH_ROWS)

typedef struct Search {
    const TileMap *map;
    int first_col;                  /* the column of the window's left edge */
    float cost[CELLS];              /* seconds to each cell; FLT_MAX: not reached */
    float rise[CELLS];              /* the step that got there... */
    uint8_t move[CELLS];
    int16_t from[CELLS];            /* ...and where from (-1: the start) */
    int16_t open[CELLS];            /* reached, not yet left */
    int open_count;
    bool listed[CELLS];             /* it is in `open` */
} Search;

bool dog_can_stand(const TileMap *map, DogCell cell)
{
    return cell.row >= 0 && cell.row < map->rows && !tilemap_is_solid(map, cell.col, cell.row) &&
           (tilemap_is_support(map, cell.col, cell.row + 1) || tilemap_get(map, cell.col, cell.row) == TILE_LADDER ||
            tilemap_get(map, cell.col, cell.row + 1) == TILE_LADDER);
}

bool dog_floor_below(const TileMap *map, DogCell *cell)
{
    for (int row = cell->row; row < map->rows; row++) {
        const DogCell here = { cell->col, row };
        if (dog_can_stand(map, here)) {
            *cell = here;
            return true;
        }
    }
    return false;
}

Vec2 dog_cell_feet(DogCell cell)
{
    return (Vec2){ ((float)cell.col + 0.5f) * (float)TILE_SIZE, (float)((cell.row + 1) * TILE_SIZE) };
}

/* ---- Leaps --------------------------------------------------------------- */

static float rise_time(Vec2 from, Vec2 to, float rise)
{
    return sqrtf(2.0f * (from.y - (minf(from.y, to.y) - rise)) / GRAVITY);
}

float dog_leap_time(Vec2 from, Vec2 to, float rise)
{
    return rise_time(from, to, rise) + rise_time(to, from, rise);
}

Vec2 dog_leap_at(Vec2 from, Vec2 to, float rise, float t)
{
    const float u = clampf(t / dog_leap_time(from, to, rise), 0.0f, 1.0f);
    const float fall = t - rise_time(from, to, rise);
    return (Vec2){ from.x + (to.x - from.x) * u, minf(from.y, to.y) - rise + 0.5f * GRAVITY * fall * fall };
}

static bool leap_is_clear(const TileMap *map, Vec2 from, Vec2 to, float rise, float seconds)
{
    for (float t = TICK_DT; t < seconds; t += TICK_DT) {
        const Vec2 at = dog_leap_at(from, to, rise, t);
        if (tilemap_rect_is_blocked(map, (Rect){ at.x - BARNEY_WIDTH / 2.0f, at.y - BARNEY_HEIGHT, BARNEY_WIDTH, BARNEY_HEIGHT })) {
            return false;
        }
    }
    return true;
}

/* ---- The search ---------------------------------------------------------- */

static DogCell cell_of(const Search *search, int at)
{
    return (DogCell){ search->first_col + at % DOG_PATH_COLS, at / DOG_PATH_COLS };
}

static bool in_window(const Search *search, DogCell cell)
{
    return cell.col >= search->first_col && cell.col < search->first_col + DOG_PATH_COLS && cell.row >= 0 && cell.row < DOG_PATH_ROWS;
}

static int index_of(const Search *search, DogCell cell)
{
    return cell.row * DOG_PATH_COLS + cell.col - search->first_col;
}

static void reach(Search *search, int from, int to, float cost, DogMove move, float rise)
{
    if (cost >= search->cost[to]) {
        return;
    }
    search->cost[to] = cost;
    search->rise[to] = rise;
    search->move[to] = (uint8_t)move;
    search->from[to] = (int16_t)from;
    if (!search->listed[to]) {
        search->listed[to] = true;
        search->open[search->open_count++] = (int16_t)to;
    }
}

/* The cell reached soonest of those not yet left, taken off the list; -1 when there are none. */
static int take_soonest(Search *search)
{
    int best = -1;
    for (int i = 0; i < search->open_count; i++) {
        if (best < 0 || search->cost[search->open[i]] < search->cost[search->open[best]]) {
            best = i;
        }
    }
    if (best < 0) {
        return -1;
    }
    const int at = search->open[best];
    search->open[best] = search->open[--search->open_count];
    search->listed[at] = false;
    return at;
}

/* Can he simply walk from `a` to `b`, on one row? Then there is nothing to leap over. */
static bool walks_to(const TileMap *map, DogCell a, DogCell b)
{
    const int dir = b.col > a.col ? 1 : -1;
    for (int col = a.col + dir; col != b.col; col += dir) {
        if (!dog_can_stand(map, (DogCell){ col, a.row })) {
            return false;
        }
    }
    return true;
}

/* The lowest leap from cell `at` to `to` that is neither too fast nor blocked. */
static void try_leap(Search *search, int at, DogCell from, DogCell to)
{
    static const float k_rises[3] = { 6.0f, 22.0f, 44.0f };
    const Vec2 a = dog_cell_feet(from), b = dog_cell_feet(to);
    const int target = index_of(search, to);
    for (int i = 0; i < 3; i++) {
        const float seconds = dog_leap_time(a, b, k_rises[i]);
        const float cost = search->cost[at] + seconds + BARNEY_LEAP_COST;
        if (cost >= search->cost[target]) {
            return;                                     /* (a higher one takes longer still) */
        }
        if (fabsf(b.x - a.x) <= BARNEY_LEAP_SPEED * seconds && leap_is_clear(search->map, a, b, k_rises[i], seconds)) {
            reach(search, at, target, cost, DOG_LEAP, k_rises[i]);
            return;
        }
    }
}

static void leave(Search *search, int at)
{
    const TileMap *map = search->map;
    const DogCell from = cell_of(search, at);
    for (int dir = -1; dir <= 1; dir += 2) {
        const DogCell beside = { from.col + dir, from.row };
        if (in_window(search, beside) && dog_can_stand(map, beside)) {
            reach(search, at, index_of(search, beside), search->cost[at] + (float)TILE_SIZE / BARNEY_RUN_SPEED, DOG_WALK, 0.0f);
        }
        const DogCell over = { from.col, from.row + dir };                          /* (the lower of the two has to be the ladder) */
        if (in_window(search, over) && tilemap_get(map, from.col, dir > 0 ? over.row : from.row) == TILE_LADDER && dog_can_stand(map, over)) {
            reach(search, at, index_of(search, over), search->cost[at] + (float)TILE_SIZE / BARNEY_CLIMB_SPEED, DOG_CLIMB, 0.0f);
        }
    }
    for (int col = from.col - BARNEY_LEAP_COLS; col <= from.col + BARNEY_LEAP_COLS; col++) {
        for (int row = from.row - BARNEY_LEAP_ROWS; row < DOG_PATH_ROWS; row++) {
            const DogCell to = { col, row };
            if (in_window(search, to) && dog_can_stand(map, to) && !(row == from.row && walks_to(map, from, to))) {
                try_leap(search, at, from, to);
            }
        }
    }
}

/* The first goal in this cell that is reached in time, or -1. */
static int goal_at(const DogGoal *goals, int count, DogCell cell, float cost)
{
    for (int i = 0; i < count; i++) {
        if (goals[i].cell.col == cell.col && goals[i].cell.row == cell.row && cost <= goals[i].seconds) {
            return i;
        }
    }
    return -1;
}

/* The steps from the start to cell `end`: the first DOG_PATH_STEPS of them. */
static void write_path(const Search *search, int end, DogPath *path)
{
    path->length = 0;
    for (int at = end; search->from[at] >= 0; at = search->from[at]) {
        path->length++;
    }
    path->count = path->length < DOG_PATH_STEPS ? path->length : DOG_PATH_STEPS;
    int k = path->length - 1;
    for (int at = end; k >= 0; at = search->from[at], k--) {
        if (k < DOG_PATH_STEPS) {
            path->steps[k] = (DogStep){ cell_of(search, at), (DogMove)search->move[at], search->rise[at] };
        }
    }
}

int dog_path_find(const TileMap *map, DogCell from, const DogGoal *goals, int count, DogCell toward, DogPath *path)
{
    Search search;
    search.map = map;
    search.first_col = from.col - DOG_PATH_COLS / 2;
    search.open_count = 0;
    for (int i = 0; i < CELLS; i++) {
        search.cost[i] = FLT_MAX;
        search.from[i] = -1;
        search.listed[i] = false;
    }
    reach(&search, -1, index_of(&search, from), 0.0f, DOG_WALK, 0.0f);

    int found = -1, nearest = index_of(&search, from), nearest_gap = INT32_MAX;
    for (int at = take_soonest(&search); at >= 0; at = take_soonest(&search)) {
        const DogCell cell = cell_of(&search, at);
        found = goal_at(goals, count, cell, search.cost[at]);
        if (found >= 0) {
            nearest = at;
            break;
        }
        const int gap = abs(cell.col - toward.col) + 2 * abs(cell.row - toward.row);
        if (gap < nearest_gap) {
            nearest = at;
            nearest_gap = gap;
        }
        if (count == 0 && gap == 0) {
            break;                                      /* (nothing else to look for) */
        }
        leave(&search, at);
    }
    write_path(&search, nearest, path);
    path->arrives = found >= 0 || nearest_gap == 0;
    return found;
}
