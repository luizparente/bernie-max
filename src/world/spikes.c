/*
 * spikes.[ch] - The rock-candy spikes of Gingerbread Village (see spikes.h).
 */
#include "world/spikes.h"

#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/rng.h"

#define SPIKE_STREAM         0x5B1E7C3Du
#define SPIKE_VARIANTS       3
#define SPIKE_SPRING_CLEAR_PX (6.0f * (float)TILE_SIZE)

void spikes_clear(SpikeField *spikes)
{
    memset(spikes, 0, sizeof *spikes);
}

bool spikes_add(SpikeField *spikes, Vec2 feet, int tiles, int variant)
{
    for (int i = 0; i < MAX_SPIKES; i++) {
        if (!spikes->items[i].active) {
            spikes->items[i] = (Spike){ .active = true, .feet = feet, .tiles = tiles, .variant = variant % SPIKE_VARIANTS };
            return true;
        }
    }
    return false;
}

Rect spike_rect(const Spike *spike)
{
    /* The crystals' points are narrower than their feet: the box is a little inside the cluster. */
    return (Rect){ spike->feet.x + 2.0f, spike->feet.y - SPIKE_HEIGHT, (float)(spike->tiles * TILE_SIZE) - 4.0f, SPIKE_HEIGHT };
}

static int street_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_get(map, col, row) == TILE_GROUND) {
            return row;
        }
    }
    return -1;
}

static bool spot_is_good(const TileMap *map, int col, int tiles, int *surface)
{
    const int row = street_row(map, col);
    if (row < 0) {
        return false;
    }
    for (int dc = -1; dc <= tiles; dc++) {
        if (street_row(map, col + dc) != row) {
            return false;
        }
        for (int up = 1; up <= SPIKE_AIR_ROWS; up++) {
            if (row - up < 0 || tilemap_get(map, col + dc, row - up) != TILE_EMPTY) {
                return false;
            }
        }
    }
    *surface = row;
    return true;
}

int spikes_place(SpikeField *spikes, const TileMap *map, uint32_t seed, int first_col, int last_col, const SpringField *springs)
{
    spikes_clear(spikes);
    Rng rng;
    rng_seed(&rng, rng_hash(seed ^ SPIKE_STREAM));
    int placed = 0;
    int col = first_col + rng_range(&rng, 0, SPIKE_GAP_MAX_COLS - SPIKE_GAP_MIN_COLS);
    while (col <= last_col && placed < MAX_SPIKES) {
        const int tiles = rng_range(&rng, 1, SPIKE_WIDTH_TILES_MAX);
        int row;
        bool near_spring = false;
        for (int i = 0; springs != NULL && i < MAX_SPRINGS; i++) {
            near_spring = near_spring || (springs->items[i].active && fabsf(springs->items[i].feet.x - ((float)col + 0.5f) * (float)TILE_SIZE) < SPIKE_SPRING_CLEAR_PX);
        }
        if (near_spring || !spot_is_good(map, col, tiles, &row)) {
            col++;
            continue;
        }
        if (spikes_add(spikes, (Vec2){ (float)(col * TILE_SIZE), (float)(row * TILE_SIZE) }, tiles, rng_range(&rng, 0, SPIKE_VARIANTS - 1))) {
            placed++;
        }
        col += rng_range(&rng, SPIKE_GAP_MIN_COLS, SPIKE_GAP_MAX_COLS);
    }
    return placed;
}

void spikes_update(SpikeField *spikes)
{
    for (int i = 0; i < MAX_SPIKES; i++) {
        spikes->items[i].events = 0;
    }
}

int spikes_touching(SpikeField *spikes, Rect body)
{
    for (int i = 0; i < MAX_SPIKES; i++) {
        Spike *spike = &spikes->items[i];
        if (spike->active && rect_overlaps(spike_rect(spike), body)) {
            spike->events |= SPIKE_EVENT_HIT;
            return i;
        }
    }
    return -1;
}

int spikes_count(const SpikeField *spikes)
{
    int count = 0;
    for (int i = 0; i < MAX_SPIKES; i++) {
        count += spikes->items[i].active ? 1 : 0;
    }
    return count;
}
