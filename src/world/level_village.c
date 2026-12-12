/*
 * level_village.[ch] - What makes a level Gingerbread Village (see level_village.h).
 */
#include "world/level_village.h"

#include <math.h>

#include "core/config.h"
#include "core/mathutil.h"
#include "core/tuning.h"
#include "world/level_builder.h"
#include "world/level_village_sky.h"

#define TUNNEL_ROOF_ROW   (BASE_SURFACE_ROW - 1 - VILLAGE_TUNNEL_OPEN_ROWS)   /* the slab of hard candy over the tunnel */
#define STEP_SHELF_ROW    (BASE_SURFACE_ROW - 2)                              /* the first waffle ledge up to it: a jump from the street */
#define ARENA_LOW_ROW     (BASE_SURFACE_ROW - 2)                              /* the arena's waffle ledges: low... */
#define ARENA_HIGH_ROW    (BASE_SURFACE_ROW - 4)                              /* ...and high (a jump up from a low one) */

/* How much of its plain weight each hazard keeps in each part of the village, in percent: the gate is the street as it is, the rooftops are steps and houses,
 * after the underpass the street is quiet, and Syrup Falls is syrup. The foundry has none (it is built). */
static const int k_zone_percent[VILLAGE_ZONE_COUNT][HAZARD_KIND_COUNT] = {
    /*                     pit  step block bar  field thin */
    [VILLAGE_ZONE_GATE]      = { 100, 80,  100, 100, 0,    0 },
    [VILLAGE_ZONE_ROOFTOPS]  = { 50,  200, 200, 100, 0,    0 },
    [VILLAGE_ZONE_UNDERPASS] = { 60,  60,  60,  100, 0,    0 },
    [VILLAGE_ZONE_FALLS]     = { 120, 0,   30,  40,  300,  0 },
    [VILLAGE_ZONE_FOUNDRY]   = { 0,   0,   0,   0,   0,    0 },
};

VillageZone village_zone_at(int col, int length_cols)
{
    const float share = (float)col / (float)length_cols;
    if (col >= length_cols - VILLAGE_FOUNDRY_COLS) {
        return VILLAGE_ZONE_FOUNDRY;
    }
    if (share < VILLAGE_ROOFTOPS_FROM_SHARE) {
        return VILLAGE_ZONE_GATE;
    }
    if (share < VILLAGE_UNDERPASS_FROM_SHARE) {
        return VILLAGE_ZONE_ROOFTOPS;
    }
    return share < VILLAGE_FALLS_FROM_SHARE ? VILLAGE_ZONE_UNDERPASS : VILLAGE_ZONE_FALLS;
}

int village_scale_weight(const Builder *b, HazardKind kind, int base)
{
    return base * k_zone_percent[village_zone_at(b->col, b->params->length_cols)][kind] / 100;
}

bool village_underpass_due(const Builder *b, const VillageLayout *layout)
{
    return layout->tunnel_last == 0 &&
           village_zone_at(b->col, b->params->length_cols) >= VILLAGE_ZONE_UNDERPASS;
}

void village_emit_underpass(Builder *b, VillageLayout *layout)
{
    b->elevation = 0;                   /* the street drops to the base: a step down, whatever its height */
    layout->tunnel_first = b->col + VILLAGE_TUNNEL_IN_COLS;
    layout->tunnel_last = b->col + VILLAGE_UNDERPASS_COLS - VILLAGE_TUNNEL_IN_COLS - 1;
    emit_flat(b, VILLAGE_UNDERPASS_COLS, false);
}

bool village_falls_due(const Builder *b, const VillageLayout *layout)
{
    return layout->falls_first == 0 && village_zone_at(b->col, b->params->length_cols) >= VILLAGE_ZONE_FALLS;
}

void village_emit_falls(Builder *b, VillageLayout *layout)
{
    b->elevation = 0;
    layout->falls_first = b->col;
    emit_flat(b, b->params->flat_min_cols, false);
}

void village_emit_foundry(Builder *b, VillageLayout *layout)
{
    b->elevation = 0;
    layout->gate_first = b->params->length_cols - VILLAGE_FOUNDRY_COLS;
    layout->arena_first = b->params->length_cols - VILLAGE_ARENA_COLS;
    emit_flat(b, b->params->length_cols - b->col, false);
}

/* The roof over the tunnel, and the waffle ledges that lead up to it from the street (the rooftop route over it). */
static void carve_underpass(Level *level)
{
    TileMap *map = &level->map;
    const VillageLayout *v = &level->village;
    for (int col = v->tunnel_first; col <= v->tunnel_last; col++) {
        tilemap_set(map, col, TUNNEL_ROOF_ROW, TILE_BRICK);
    }
    for (int col = v->tunnel_first - VILLAGE_TUNNEL_IN_COLS; col < v->tunnel_first; col++) {
        tilemap_set(map, col, STEP_SHELF_ROW, TILE_SHELF);
    }
}

/* The gate and the arena are the street going on (no ceiling, no cut to another scene): the tank waits at its end, and in the arena are waffle ledges to stand on that it cannot reach. */
static void carve_foundry(Level *level, uint32_t seed)
{
    TileMap *map = &level->map;
    const VillageLayout *v = &level->village;
    (void)tank_place(&level->tank, map, seed, v->arena_first, TANK_FROM_END_COLS);
    const int cols = map->cols - v->arena_first;
    for (int i = 0; i < 4; i++) {
        tilemap_set(map, v->arena_first + cols / 5 + i, ARENA_LOW_ROW, TILE_SHELF);
        tilemap_set(map, v->arena_first + cols - cols / 5 - 4 + i, ARENA_LOW_ROW, TILE_SHELF);
        tilemap_set(map, v->arena_first + cols / 2 - 2 + i, ARENA_HIGH_ROW, TILE_SHELF);
    }
}

/* The column of the first Icing Sniper, or -1 when there is none. */
static int first_sniper_col(const SniperField *snipers)
{
    int first = -1;
    for (int i = 0; i < MAX_SNIPERS; i++) {
        const int col = (int)(snipers->items[i].feet.x / (float)TILE_SIZE);
        first = snipers->items[i].active && (first < 0 || col < first) ? col : first;
    }
    return first;
}

/* The Frosted Gate always shows a first Icing Sniper: where chance has put no house with a flat roof by then, a small one is built on the first flat stretch of street (bricks VILLAGE_FIRST_PERCH_ROWS high, three wide). */
static void lay_first_perch(Level *level)
{
    TileMap *map = &level->map;
    const int last = (int)((float)map->cols * VILLAGE_ROOFTOPS_FROM_SHARE);
    for (int col = SPAWN_COL + SNIPER_FIRST_FROM_COL + 6; col < last; col++) {
        int row = 0;
        while (row < map->rows && tilemap_get(map, col, row) != TILE_GROUND) {
            row++;
        }
        bool open = row < map->rows && row > VILLAGE_FIRST_PERCH_ROWS + SNIPER_AIR_ROWS;
        for (int dc = -3; dc <= 3 && open; dc++) {
            open = tilemap_get(map, col + dc, row) == TILE_GROUND;
            for (int up = 1; up <= VILLAGE_FIRST_PERCH_ROWS + SNIPER_AIR_ROWS && open; up++) {
                open = tilemap_get(map, col + dc, row - up) == TILE_EMPTY;
            }
        }
        if (open) {
            for (int dc = -1; dc <= 1; dc++) {
                for (int r = 1; r <= VILLAGE_FIRST_PERCH_ROWS; r++) {
                    tilemap_set(map, col + dc, row - r, TILE_BRICK);
                }
            }
            return;
        }
    }
}

void carve_village(Level *level, const LevelParams *p, uint32_t seed)
{
    (void)p;
    carve_underpass(level);
    carve_foundry(level, seed);
    /* The street's folk, once the roofs stand (they look for open air over flat ground). */
    const int sniper_last = level->village.gate_first - VILLAGE_SNIPER_END_MARGIN_COLS;
    (void)snipers_place(&level->snipers, &level->map, seed, SPAWN_COL, sniper_last, 100);
    const int gate_end = (int)((float)level->map.cols * VILLAGE_ROOFTOPS_FROM_SHARE);
    if (first_sniper_col(&level->snipers) < 0 || first_sniper_col(&level->snipers) >= gate_end) {
        lay_first_perch(level);
        (void)snipers_place(&level->snipers, &level->map, seed, SPAWN_COL, sniper_last, 100);
    }
    (void)crushers_place(&level->crushers, &level->map, seed, level->village.falls_first + VILLAGE_CRUSHER_START_MARGIN_COLS,
                         level->village.gate_first - VILLAGE_CRUSHER_END_MARGIN_COLS, 100);
    (void)grunts_place(&level->grunts, &level->map, seed, SPAWN_COL + VILLAGE_GRUNT_START_MARGIN_COLS,
                       level->village.gate_first - VILLAGE_GRUNT_END_MARGIN_COLS, 100);
    /* Gumdrop springs on the open street (never in the tunnel: they need the air over them), the frozen villagers (no grunt or spring is left among them), the sky
     * ledges over the red springs, and then the rock-candy spikes, which keep clear of the springs and the villagers. */
    (void)springs_place(&level->springs, &level->map, seed, SPAWN_COL + VILLAGE_SPRING_START_MARGIN_COLS,
                        level->village.gate_first - VILLAGE_SPRING_END_MARGIN_COLS);
    (void)villagers_place(&level->villagers, &level->map, seed, SPAWN_COL + VILLAGER_FIRST_MARGIN_COLS,
                          level->village.gate_first - VILLAGER_END_MARGIN_COLS, VILLAGER_COUNT);
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *villager = &level->villagers.items[i];
        for (int g = 0; g < MAX_GRUNTS && villager->active; g++) {
            Grunt *grunt = &level->grunts.items[g];
            if (grunt->active && fabsf(grunt->body.pos.x + grunt->body.size.x / 2.0f - villager->feet.x) < VILLAGER_CLEAR_PX) {
                grunt->active = false;
            }
        }
        for (int s = 0; s < MAX_SPRINGS && villager->active; s++) {
            Spring *spring = &level->springs.items[s];
            spring->active = spring->active && fabsf(spring->feet.x - villager->feet.x) >= VILLAGER_CLEAR_PX;
        }
    }
    (void)carve_village_sky(level, seed);
    (void)spikes_place(&level->spikes, &level->map, seed, SPAWN_COL + VILLAGE_SPIKE_START_MARGIN_COLS,
                       level->village.gate_first - VILLAGE_SPIKE_END_MARGIN_COLS, &level->springs);
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        const Villager *villager = &level->villagers.items[i];
        for (int s = 0; s < MAX_SPIKES && villager->active; s++) {
            Spike *spike = &level->spikes.items[s];
            spike->active = spike->active && fabsf(spike->feet.x + (float)(spike->tiles * TILE_SIZE) / 2.0f - villager->feet.x) >= VILLAGER_CLEAR_PX;
        }
    }
}
