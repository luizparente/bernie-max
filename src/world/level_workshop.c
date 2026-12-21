/*
 * level_workshop.c - What makes a level the Elf Workshop (see level_workshop.h).
 */
#include "world/level_workshop.h"

#include <math.h>

#include "core/config.h"
#include "core/rng.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "world/attic.h"
#include "world/level_gauntlet.h"
#include "world/level_builder.h"

/* How much of its plain weight each hazard keeps in each part of the workshop, in percent: the dock is crates, the alley is gaps to time between belts, the loft is steps and
 * blocks (a climb), the boiler hall is pits over the furnace; the hall and the final belt are laid flat. */
static const int k_zone_percent[WORKSHOP_ZONE_COUNT][HAZARD_KIND_COUNT] = {
    /*                      pit  step block bar  field thin */
    [WORKSHOP_ZONE_DOCK]   = { 60,  100, 160,  100, 0,    0 },
    [WORKSHOP_ZONE_ALLEY]  = { 130, 40,  60,   80,  0,    0 },
    [WORKSHOP_ZONE_LOFT]   = { 30,  320, 200,  50,  0,    0 },
    [WORKSHOP_ZONE_HALL]   = { 0,   0,   0,    0,   0,    0 },
    [WORKSHOP_ZONE_BOILER] = { 220, 60,  40,   30,  0,    0 },
    [WORKSHOP_ZONE_EXIT]   = { 0,   0,   0,    0,   0,    0 },
};

WorkshopZone workshop_zone_at(int col, int length_cols, const WorkshopLayout *layout)
{
    if (col >= length_cols - WORKSHOP_EXIT_COLS) {
        return WORKSHOP_ZONE_EXIT;
    }
    if (layout->hall_first > 0) {
        if (col >= layout->hall_first && col <= layout->hall_last) {
            return WORKSHOP_ZONE_HALL;
        }
        if (col > layout->hall_last) {
            return WORKSHOP_ZONE_BOILER;
        }
    }
    const float share = (float)col / (float)length_cols;
    if (share < WORKSHOP_ALLEY_FROM_SHARE) {
        return WORKSHOP_ZONE_DOCK;
    }
    return share < WORKSHOP_LOFT_FROM_SHARE ? WORKSHOP_ZONE_ALLEY : WORKSHOP_ZONE_LOFT;
}

int workshop_scale_weight(const Builder *b, HazardKind kind, int base)
{
    return base * k_zone_percent[workshop_zone_at(b->col, b->params->length_cols, &b->layout)][kind] / 100;
}

bool workshop_hall_due(const Builder *b, const WorkshopLayout *layout, int limit)
{
    return layout->hall_first == 0 && (float)b->col / (float)b->params->length_cols >= WORKSHOP_HALL_FROM_SHARE &&
           b->col + WORKSHOP_HALL_COLS + b->params->flat_min_cols <= limit;
}

void workshop_emit_hall(Builder *b, WorkshopLayout *layout)
{
    b->elevation = 0;
    layout->hall_first = b->col;
    layout->hall_last = b->col + WORKSHOP_HALL_COLS - 1;
    layout->boiler_first = layout->hall_last + 1;
    emit_flat(b, WORKSHOP_HALL_COLS, false);
}

void workshop_emit_exit(Builder *b, WorkshopLayout *layout)
{
    b->elevation = 0;
    layout->exit_first = b->params->length_cols - WORKSHOP_EXIT_COLS;
}

/* The row of the first floor tile down `col` (ground, belt or bricks), or -1. */
static int floor_row_of(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        const TileType tile = tilemap_get(map, col, row);
        if (tile == TILE_GROUND || tile == TILE_BELT || tile == TILE_BRICK) {
            return row;
        }
    }
    return -1;
}

/* ---- What is already standing where a new thing would go ----------------- */

typedef struct Taken {
    float x[192];
    float r[192];
    int n;
} Taken;

static bool clear_of(const Taken *taken, float x, float r)
{
    for (int i = 0; i < taken->n; i++) {
        if (fabsf(taken->x[i] - x) < taken->r[i] + r) {
            return false;
        }
    }
    return true;
}

static void take(Taken *taken, float x, float r)
{
    if (taken->n < (int)(sizeof taken->x / sizeof taken->x[0])) {
        taken->x[taken->n] = x;
        taken->r[taken->n] = r;
        taken->n++;
    }
}

/* ---- The Paint and Packing Hall: a gallery over the floor, the Yo-Yo and the caged elves ---- */

static void lay_hall(Level *level, uint32_t seed)
{
    const WorkshopLayout *lay = &level->workshop.layout;
    TileMap *map = &level->map;
    if (lay->hall_first == 0) {
        return;                                         /* a level too short for it */
    }
    const int floor = floor_row_of(map, lay->hall_first + 2);
    const int first = lay->hall_first + WORKSHOP_HALL_EDGE_COLS;
    const int last = lay->hall_last - WORKSHOP_HALL_EDGE_COLS;
    const int top = floor - WORKSHOP_HALL_GALLERY_ROWS;
    for (int col = first; col <= last; col++) {
        tilemap_set(map, col, top, TILE_SHELF);
    }
    for (int row = top - 1; row < floor; row++) {                           /* a ladder up at each end, from the tile over the shelf */
        tilemap_set(map, first - 1, row, TILE_LADDER);
        tilemap_set(map, last + 1, row, TILE_LADDER);
    }
    /* Gift boxes standing on it, a few coins each: in the middle of three equal parts of it, so none stands where a caged elf does (the elves are in the middle of two:
     * a box under a cage walled Bernie off from that elf, while the elves on the floor let him pass: the user, 2026-12-13, "all of them non-movement-blocking"). */
    for (int i = 0; i < WORKSHOP_GALLERY_PRESENTS; i++) {
        tilemap_set(map, first + (2 * i + 1) * (last - first) / (2 * WORKSHOP_GALLERY_PRESENTS), top - 1, TILE_PRESENT);
    }
    /* Five elves in cages: three on the floor, two on the gallery. */
    (void)villagers_place(&level->villagers, map, seed, first, last, WORKSHOP_FLOOR_ELVES);
    for (int i = 0; i < WORKSHOP_GALLERY_ELVES; i++) {
        const int col = first + (2 * i + 1) * (last - first) / (2 * WORKSHOP_GALLERY_ELVES);
        (void)villagers_add(&level->villagers, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)(top * TILE_SIZE) }, i);
    }
    level->workshop.attic = attic_build(map, first + WORKSHOP_ATTIC_HATCH_COLS);       /* the hidden loft over the gallery's middle (after the elves: they look for the street from the top) */
    level->lantern = (FireLanternPickup){ .active = true, .yoyo = true,                /* the Yo-Yo's gift box stands in the loft, behind the hatch that the fifth freed elf opens */
        .base = { ((float)(level->workshop.attic.hatch_col + WORKSHOP_YOYO_ATTIC_COLS) + 0.5f) * (float)TILE_SIZE, (float)(attic_floor_row() * TILE_SIZE) } };
}

/* ---- The moving platforms ----------------------------------------------- */

/* Catwalks over the pits of the alley and the boiler hall, and a lift (with a shelf of presents at the top of its travel) on the loft's long floors. */
static void lay_movers(Level *level, uint32_t seed)
{
    const WorkshopLayout *lay = &level->workshop.layout;
    TileMap *map = &level->map;
    MoverField *movers = &level->workshop.movers;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x3A11CA7Eu));
    const int end = lay->exit_first > 0 ? lay->exit_first : map->cols;
    int col = SPAWN_COL + 8;
    int lift_col = lay->loft_first + MOVER_LIFT_GAP_MIN_COLS / 2;
    while (col < end - 4) {
        const WorkshopZone zone = workshop_zone_at(col, map->cols, lay);
        if (floor_row_of(map, col) >= 0) {
            if (zone == WORKSHOP_ZONE_LOFT && col >= lift_col) {
                const int row = floor_row_of(map, col);
                bool good = true;
                for (int dc = 0; dc < MOVER_LIFT_COLS + MOVER_SHELF_COLS && good; dc++) {
                    good = floor_row_of(map, col + dc) == row;
                    for (int up = 1; up <= MOVER_LIFT_ROWS + 2 && good; up++) {
                        good = row - up >= 0 && tilemap_get(map, col + dc, row - up) == TILE_EMPTY;
                    }
                }
                if (good) {
                    const float x = (float)(col * TILE_SIZE);
                    (void)movers_add(movers, MOVER_LIFT, (Vec2){ x, (float)(row * TILE_SIZE) - MOVER_THICK }, (Vec2){ x, (float)((row - MOVER_LIFT_ROWS) * TILE_SIZE) },     /* (it rests ON the floor, its slab never inside it) */
                                     (float)(MOVER_LIFT_COLS * TILE_SIZE), rng_float(&rng, 0.0f, MOVER_LIFT_PERIOD));
                    for (int dc = MOVER_LIFT_COLS; dc < MOVER_LIFT_COLS + MOVER_SHELF_COLS; dc++) {
                        tilemap_set(map, col + dc, row - MOVER_LIFT_ROWS, TILE_SHELF);
                    }
                    tilemap_set(map, col + MOVER_LIFT_COLS + 1, row - MOVER_LIFT_ROWS - 1, TILE_PRESENT);
                    tilemap_set(map, col + MOVER_LIFT_COLS + 2, row - MOVER_LIFT_ROWS - 1, TILE_PRESENT);
                    lift_col = col + rng_range(&rng, MOVER_LIFT_GAP_MIN_COLS, MOVER_LIFT_GAP_MAX_COLS);
                    col += MOVER_LIFT_COLS + MOVER_SHELF_COLS;
                    continue;
                }
            }
            col++;
            continue;
        }
        /* A pit: [col, last]. */
        int last = col;
        while (last + 1 < map->cols && floor_row_of(map, last + 1) < 0) {
            last++;
        }
        const int left = floor_row_of(map, col - 1);
        const int right = floor_row_of(map, last + 1);
        const int width = last - col + 1;
        const bool bridge = (zone == WORKSHOP_ZONE_BOILER || zone == WORKSHOP_ZONE_ALLEY) && left >= 0 && left == right &&
                            rng_percent(&rng, zone == WORKSHOP_ZONE_BOILER ? WORKSHOP_CATWALK_BOILER_PERCENT : WORKSHOP_CATWALK_ALLEY_PERCENT);
        if (bridge && width > MOVER_CATWALK_COLS) {                     /* (it shuttles inside the pit's own columns: a moving platform never overlaps the floor, the user's rule, 2026-12-20) */
            const float top = (float)(left * TILE_SIZE);
            const float from = (float)(col * TILE_SIZE);
            const float to = (float)((last + 1) * TILE_SIZE - MOVER_CATWALK_COLS * TILE_SIZE);
            (void)movers_add(movers, MOVER_CATWALK, (Vec2){ from, top }, (Vec2){ to, top }, (float)(MOVER_CATWALK_COLS * TILE_SIZE), rng_float(&rng, 0.0f, MOVER_CATWALK_PERIOD));
        }
        col = last + 1;
    }
}

/* ---- Toy-chute warps ----------------------------------------------------- */

/* Is the stretch `half` px each side of `x` free of every creature, machine, cage, cog, curtain and moving platform the level holds (a pipe's own tile each side included)? */
static void take_what_stands(const Level *level, Taken *taken_out, bool with_walkers)
{
    const Workshop *w = &level->workshop;
    Taken taken = { .n = 0 };
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (level->villagers.items[i].active) {
            take(&taken, level->villagers.items[i].feet.x, WORKSHOP_CLEAR_PX / 2.0f);
        }
    }
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        if (w->chuggers.items[i].active) {
            take(&taken, (w->chuggers.items[i].rail_left + w->chuggers.items[i].rail_right + CHUGGER_WIDTH) / 2.0f, (float)(CHUGGER_RAIL_COLS * TILE_SIZE) / 2.0f);
        }
    }
    for (int i = 0; i < MAX_PRESSES; i++) {
        if (w->presses.items[i].active) {
            take(&taken, w->presses.items[i].base.x, PRESS_WIDTH / 2.0f);
        }
    }
    for (int i = 0; i < MAX_STEAMS; i++) {
        if (w->steams.items[i].active) {
            take(&taken, w->steams.items[i].base.x, STEAM_JET_WIDTH / 2.0f);
        }
    }
    for (int i = 0; i < MAX_JUMPERS && with_walkers; i++) {
        if (w->jumpers.items[i].active) {
            take(&taken, w->jumpers.items[i].feet.x, JUMPER_BOX_WIDTH / 2.0f);
        }
    }
    for (int i = 0; i < MAX_CHUTES; i++) {
        if (w->rollers.chutes[i].active) {
            take(&taken, w->rollers.chutes[i].mouth.x, (float)TILE_SIZE);
        }
    }
    for (int i = 0; i < MAX_TRUNDLERS && with_walkers; i++) {
        if (w->trundlers.items[i].active) {
            take(&taken, w->trundlers.items[i].home_x, (float)TILE_SIZE);
        }
    }
    for (int i = 0; i < MAX_VALVES; i++) {
        if (w->valves.items[i].active) {
            take(&taken, w->valves.items[i].pos.x, (float)TILE_SIZE);
        }
    }
    for (int i = 0; i < MAX_COGS; i++) {
        if (w->cogs.items[i].active) {
            take(&taken, w->cogs.items[i].centre.x, COG_RADIUS_PX);
        }
    }
    for (int i = 0; i < MAX_TINSELS; i++) {
        if (w->tinsels.items[i].active) {
            const Rect box = tinsel_rect(&w->tinsels.items[i]);
            take(&taken, box.x + box.w / 2.0f, box.w / 2.0f);
        }
    }
    *taken_out = taken;
}

static bool nothing_stands_at(const void *context, float x, float half)
{
    const Level *level = context;
    Taken taken;
    take_what_stands(level, &taken, true);
    return clear_of(&taken, x, half) && !movers_reach_x(&level->workshop.movers, x - half, x + half);
}

/* The same, but soldiers and jack-in-the-boxes do not count: the fallback clears them away from a pipe it then stands on. */
static bool nothing_fixed_stands_at(const void *context, float x, float half)
{
    const Level *level = context;
    Taken taken;
    take_what_stands(level, &taken, false);
    return clear_of(&taken, x, half) && !movers_reach_x(&level->workshop.movers, x - half, x + half);
}

/* A soldier or a box that stands on a pipe's footprint is taken away (a pipe was put there ahead of it). */
static void clear_walkers_from(Level *level, float x)
{
    Workshop *w = &level->workshop;
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        w->trundlers.items[i].active = w->trundlers.items[i].active && fabsf(w->trundlers.items[i].home_x - x) > (float)(2 * TILE_SIZE);
    }
    for (int i = 0; i < MAX_JUMPERS; i++) {
        w->jumpers.items[i].active = w->jumpers.items[i].active && fabsf(w->jumpers.items[i].feet.x - x) > (float)(2 * TILE_SIZE);
    }
}


/* Pairs of pipes along the alley and the loft (an entry and an exit that skips on), and the hidden loft's secret chute, whose exit is a pipe well on into the boiler hall. */
static void lay_warps(Level *level, uint32_t seed)
{
    const WorkshopLayout *lay = &level->workshop.layout;
    Workshop *w = &level->workshop;
    TileMap *map = &level->map;
    const int hall_first = lay->hall_first > 0 ? lay->hall_first : lay->exit_first;
    if (warps_place(&w->warps, map, seed, lay->alley_first + WARP_FIRST_MARGIN_COLS, hall_first - WARP_SKIP_MIN_COLS - 4, hall_first - WARP_BEFORE_HALL_COLS, nothing_stands_at, level) == 0) {
        (void)warps_place(&w->warps, map, seed ^ 0x5Au, lay->alley_first, hall_first - WARP_SKIP_MIN_COLS, hall_first - 6, nothing_fixed_stands_at, level);     /* none found: look again, wider, and let the walkers give way */
        for (int i = 0; i < MAX_WARPS; i++) {
            if (w->warps.items[i].active) {
                clear_walkers_from(level, w->warps.items[i].in.x);
                clear_walkers_from(level, w->warps.items[i].out.x);
            }
        }
    }
    if (!w->attic.present) {
        return;
    }
    int row;
    const int col = warps_find_spot(map, lay->hall_last + ATTIC_EXIT_FROM_HALL_COLS, lay->exit_first - 10, &row, nothing_stands_at, level);
    if (col >= 0) {
        const Vec2 in = { attic_chute_x(&w->attic), (float)(attic_floor_row() * TILE_SIZE) };
        const Vec2 out = { (float)(col + WARP_PIPE_COLS / 2) * (float)TILE_SIZE, (float)(row * TILE_SIZE) };
        if (warps_add(&w->warps, in, out, true)) {
            warp_stamp_pipe(map, out);
        }
    }
}

/* ---- Gear platforms ----------------------------------------------------- */

/* A big brass gear on the wall with a plank circling on its rim, over a flat floor of the loft or the boiler hall, and a shelf of presents one hop above the top of its turn. */
static void lay_gears(Level *level, uint32_t seed)
{
    const WorkshopLayout *lay = &level->workshop.layout;
    TileMap *map = &level->map;
    MoverField *movers = &level->workshop.movers;
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ 0x6EA2F00Du));
    const int end = lay->exit_first > 0 ? lay->exit_first : map->cols;
    int col = lay->loft_first + MOVER_GEAR_GAP_MIN_COLS / 2;
    while (col < end - MOVER_GEAR_FLAT_COLS) {
        const WorkshopZone zone = workshop_zone_at(col + MOVER_GEAR_FLAT_COLS, map->cols, lay);
        const int row = floor_row_of(map, col);
        bool good = row >= MOVER_GEAR_AIR_ROWS + 1 && workshop_zone_at(col, map->cols, lay) == zone && (zone == WORKSHOP_ZONE_LOFT || zone == WORKSHOP_ZONE_BOILER);
        for (int dc = 0; dc < MOVER_GEAR_FLAT_COLS && good; dc++) {
            good = floor_row_of(map, col + dc) == row && tilemap_get(map, col + dc, row) == TILE_GROUND;
            for (int up = 1; up <= MOVER_GEAR_AIR_ROWS && good; up++) {
                good = tilemap_get(map, col + dc, row - up) == TILE_EMPTY;
            }
        }
        const float x0 = (float)(col * TILE_SIZE);
        const float x1 = (float)((col + MOVER_GEAR_FLAT_COLS) * TILE_SIZE);
        if (!good || movers_reach_x(movers, x0, x1) || !rng_percent(&rng, MOVER_GEAR_PERCENT)) {
            col++;
            continue;
        }
        const int mid = col + 5;
        (void)movers_add_gear(movers, (Vec2){ (float)(mid * TILE_SIZE), (float)(row * TILE_SIZE) - 3.5f * (float)TILE_SIZE }, MOVER_GEAR_RADIUS_PX,
                              (float)(MOVER_GEAR_COLS * TILE_SIZE), rng_float(&rng, 0.0f, MOVER_GEAR_PERIOD));
        for (int dc = 2; dc < 2 + MOVER_SHELF_COLS - 1; dc++) {                        /* the shelf, one hop over the top of the turn, a gap's width from the plank's edge */
            tilemap_set(map, mid + dc, row - 7, TILE_SHELF);
        }
        tilemap_set(map, mid + 3, row - 8, TILE_PRESENT);
        col += MOVER_GEAR_FLAT_COLS + rng_range(&rng, MOVER_GEAR_GAP_MIN_COLS, MOVER_GEAR_GAP_MAX_COLS);
    }
}

/* ---- Everything else ------------------------------------------------------ */

static void keep_clear(Taken *taken, float x, float r, bool *active)
{
    if (!*active) {
        return;
    }
    if (clear_of(taken, x, r)) {
        take(taken, x, r);
    } else {
        *active = false;
    }
}

/* Takes away what stands where something with the right of way already does: the cages first, then the tracks, presses, vents, boxes and chutes; a soldier gives way to any of them. */
static void prune(Level *level)
{
    Workshop *w = &level->workshop;
    Taken taken = { .n = 0 };
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        if (level->villagers.items[i].active) {
            take(&taken, level->villagers.items[i].feet.x, WORKSHOP_CLEAR_PX);
        }
    }
    for (int i = 0; i < MAX_COGS; i++) {
        if (w->cogs.items[i].active) {
            take(&taken, w->cogs.items[i].centre.x, COG_RADIUS_PX);
        }
    }
    for (int i = 0; i < MAX_CHUGGERS; i++) {
        Chugger *chugger = &w->chuggers.items[i];
        keep_clear(&taken, (chugger->rail_left + chugger->rail_right + CHUGGER_WIDTH) / 2.0f, (float)(CHUGGER_RAIL_COLS * TILE_SIZE) / 2.0f + WORKSHOP_CLEAR_PX / 2.0f, &chugger->active);
    }
    for (int i = 0; i < MAX_PRESSES; i++) {
        keep_clear(&taken, w->presses.items[i].base.x, PRESS_WIDTH / 2.0f + WORKSHOP_CLEAR_PX / 2.0f, &w->presses.items[i].active);
    }
    for (int i = 0; i < MAX_STEAMS; i++) {
        keep_clear(&taken, w->steams.items[i].base.x, STEAM_JET_WIDTH / 2.0f + WORKSHOP_CLEAR_PX / 2.0f, &w->steams.items[i].active);
    }
    for (int i = 0; i < MAX_JUMPERS; i++) {
        keep_clear(&taken, w->jumpers.items[i].feet.x, JUMPER_BOX_WIDTH / 2.0f + WORKSHOP_CLEAR_PX / 2.0f, &w->jumpers.items[i].active);
    }
    for (int i = 0; i < MAX_CHUTES; i++) {
        keep_clear(&taken, w->rollers.chutes[i].mouth.x, WORKSHOP_CLEAR_PX, &w->rollers.chutes[i].active);
    }
    for (int i = 0; i < MAX_TRUNDLERS; i++) {
        Trundler *trundler = &w->trundlers.items[i];
        trundler->active = trundler->active && clear_of(&taken, trundler->home_x, WORKSHOP_CLEAR_PX / 2.0f);
    }
}

void carve_workshop(Level *level, const LevelParams *p, uint32_t seed)
{
    Workshop *w = &level->workshop;
    WorkshopLayout *layout = &w->layout;
    TileMap *map = &level->map;
    layout->alley_first = (int)((float)p->length_cols * WORKSHOP_ALLEY_FROM_SHARE);
    layout->loft_first = (int)((float)p->length_cols * WORKSHOP_LOFT_FROM_SHARE);
    const int exit_first = layout->exit_first;
    const int hall_first = layout->hall_first > 0 ? layout->hall_first : exit_first;
    const int boiler_first = layout->hall_first > 0 ? layout->boiler_first : exit_first;
    lay_hall(level, seed);

    /* The belts: on the flat runs of each part, thick in the alley; the final belt carries him all the way out. */
    static const int k_belt_percent[WORKSHOP_ZONE_COUNT] = { 45, 80, 25, 0, 45, 0 };
    const int from[WORKSHOP_ZONE_COUNT] = { SPAWN_COL + 6, layout->alley_first, layout->loft_first, hall_first, boiler_first, exit_first };
    const int to[WORKSHOP_ZONE_COUNT] = { layout->alley_first, layout->loft_first, hall_first, boiler_first, exit_first, map->cols };
    for (int zone = 0; zone < WORKSHOP_ZONE_COUNT - 1; zone++) {
        (void)belts_place(&w->belts, map, seed ^ (uint32_t)zone, from[zone], to[zone] - 1, k_belt_percent[zone]);
    }
    const int final_row = floor_row_of(map, exit_first + 3);
    (void)belts_lay(&w->belts, map, final_row, exit_first + 3, level->goal_col + 2, -1, BELT_FINAL_SPEED, false);

    /* The creatures along the whole level (one call each: their crowd thickens along it), the machines part by part. */
    const int first = SPAWN_COL + TRUNDLER_START_MARGIN_COLS;
    const int last = exit_first - TRUNDLER_END_MARGIN_COLS;
    (void)chuggers_place(&w->chuggers, map, seed, layout->alley_first, last, 100);
    (void)jumpers_place(&w->jumpers, map, seed, first, last, 100);
    (void)trundlers_place(&w->trundlers, map, seed, first, last, 100);
    (void)steams_place(&w->steams, map, seed ^ 0x11u, layout->loft_first, hall_first - 1, 100);
    (void)steams_place(&w->steams, map, seed ^ 0x22u, boiler_first, last, WORKSHOP_BOILER_STEAM_PERCENT);
    (void)steams_place(&w->steams, map, seed ^ 0x33u, layout->alley_first, layout->loft_first - 1, WORKSHOP_ALLEY_STEAM_PERCENT);
    (void)presses_place(&w->presses, map, seed ^ 0x44u, layout->alley_first, layout->loft_first - 1, 100);
    (void)presses_place(&w->presses, map, seed ^ 0x55u, boiler_first, last, 100);
    (void)rollers_place(&w->rollers, map, seed ^ 0x66u, first, layout->loft_first - 1, 100);
    (void)cogs_place(&w->cogs, map, seed ^ 0x77u, first, last, COG_PERCENT);
    prune(level);
    (void)valves_place(&w->valves, &w->steams, map, boiler_first, last);
    lay_movers(level, seed);
    lay_gears(level, seed);
    for (int i = 0; i < MAX_COGS; i++) {                                              /* a cog is not bolted where a lift, a catwalk or a gear moves */
        Cog *cog = &w->cogs.items[i];
        cog->active = cog->active && !movers_reach_x(&w->movers, cog->centre.x - COG_RADIUS_PX - 8.0f, cog->centre.x + 8.0f);
    }
    (void)tinsels_place(&w->tinsels, map, seed ^ 0x88u, layout->alley_first, hall_first - 1, 100);
    (void)tinsels_place(&w->tinsels, map, seed ^ 0x99u, boiler_first, last, 100);
    Taken standing = { .n = 0 };                                                      /* only what hangs from, or reaches up to, the roof: a press, a valve wheel, a toy chute */
    for (int i = 0; i < MAX_PRESSES; i++) {
        if (w->presses.items[i].active) {
            take(&standing, w->presses.items[i].base.x, PRESS_WIDTH / 2.0f);
        }
    }
    for (int i = 0; i < MAX_VALVES; i++) {
        if (w->valves.items[i].active) {
            take(&standing, w->valves.items[i].pos.x, (float)TILE_SIZE);
        }
    }
    for (int i = 0; i < MAX_TINSELS; i++) {                                           /* ...nor does a curtain hang over one of them (they reach up into it) */
        Tinsel *tinsel = &w->tinsels.items[i];
        const Rect box = tinsel_rect(tinsel);
        tinsel->active = tinsel->active && clear_of(&standing, box.x + box.w / 2.0f, box.w / 2.0f);
        tinsel->active = tinsel->active && !movers_reach_x(&w->movers, box.x - 1.0f, box.x + box.w + 1.0f);
        for (int c = 0; c < MAX_CHUTES; c++) {                                        /* (nor over a toy chute's pipe) */
            tinsel->active = tinsel->active && !(w->rollers.chutes[c].active && fabsf(w->rollers.chutes[c].mouth.x - (box.x + box.w / 2.0f)) < box.w / 2.0f + (float)TILE_SIZE);
        }
    }
    lay_warps(level, seed);                                                          /* last: the pipes go where nothing else stands */
    (void)level_gauntlet(level, seed);                                               /* after all of it: the final belt is crowded with soldiers and a train */
}
